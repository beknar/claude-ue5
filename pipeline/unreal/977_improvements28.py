"""The user's list of 2026-12-14 (docs/improvements28.txt; its plan docs/improvements28_plan.md, a PR a piece; C++ RD/RDList28*.cpp):
its stage on `brokenspire` (play stopped; the level is loaded if another is open). Parts (argv, comma separated):
  layers     (PR 2) the scatter's local rules of SourceArt/wilderness/layers28.json on the generator's WildBiomes, each biome's own copy
             of an entry (FRDWildFoliage.Layer28: density by noise, height and slope bands, scale and colour by noise, a cull of its own,
             the tall grasses' far form), through wild_layers28.py, then the level saved. 887 data puts them too; run this after
             887 data, 920 meadows and 926 scenery (the order of the plan: 887 data, 920 meadows, 926 scenery, 977, 944 nanite_wild,
             869), so the entries they add are ruled as well. Every key must name an entry. In play rd.WildLayers28 0 ignores them
             (and the scatter's hash is the entry's index again: the wilds as before the list); its test is 888 layers28 -Light.
             (PR 3) The same json's neighbourhood rules too (hollows and rises, water, trees, paths, a least distance, the edges of
             fields: RDList28a.cpp, decided over a margin round each chunk); their test is 888 layers28b -Light
  trails     (PR 5) the trails' worn earth: /Game/RandomDungeon/Wild/M_RD_WildTrail28 (masked: a dirt texture chosen by name from
             TRAIL_TEX, the first that exists (a path's or a dirt ground's, laid by the world's position every 3 m), its hue drawn toward
             the dirt's own from the ground's vertex colour the ribbon copies, its opacity a screen-door dither of the vertex alpha (the
             trail's ends faded), its edges (UV0's U, -1 to 1 across) ragged by a noise and the whole faded out from 100 to 125 m), put on
             the generator's WildTrailMaterial28 and the level saved. The trails themselves are the world's (RDList28c.cpp); their path
             rules are layers28.json's (run `layers` too). Its test is 888 trails28 -Light
  decals     (PR 7) the wilds' decals of the same json's "decal_looks" and "decals" through wild_decals28.py: each look's material (a
             pack's own deferred decal when it is one and compiles, else ours, M_W28_<look> under /Game/RandomDungeon/Wild28/Decals,
             else list 26's), the kinds (placement, biomes, density, size) on the generator's WildDecals28, then the level saved. Add
             "rebuild" (977 decals rebuild) to make our materials again. Assets only; no 869. In play rd.WildDecals28 0 lays none
             (RDList28e.cpp); its test is 888 decals28 -Light
  wind       (PR 8) the wind in the trees and tall grasses of SourceArt/wilderness/wind28.json's biomes (the farms, grasslands, plains,
             meadows, savannahs, the pine, boreal, taiga, autumn and aspen forests, the jungles): every tree, every grass or reed 80 cm
             high or more (the short base grass SM_Grass_2 keeps 890's sway) and the jungles' plants 40 cm or more. A material whose base
             reads a pack's own wind collection (Wildlands' and the scanned foliage's MPC_GlobalFoliage_01 through MF_Wind_01, the
             tropical and jungle MPC_Wind) is left as it is and the collection is driven in play from the sky's wind (RDList28f.cpp);
             any other base is copied under /Game/RandomDungeon/Wild/Wind28 (M28W_<base>_<crc>) with its world position offset ours
             (a Custom node on MPC_RD_Wind's Strength x Sway28 along Dir28: bent by the height over the pivot to the 1.5, gusts that
             travel with the wind, the leaves fluttering; on a material-attributes master through a Set Material Attributes node,
             URDWind28::SetAttributesWpo28), its instances copied level by level onto it (<mi>_W28<t|g|p>_<crc>) with the profile's
             numbers. MPC_RD_Wind gets Sway28 and Dir28 beside 890's Strength. Each biome's entry is written back into its list and the
             list into the generator, with WildWindMats28 (every swaying material of the wilds' plants: the components that carry
             one take the WPO distance and the shadow rule) and the packs' collections; the level saved, loaded again and read back.
             The entries' materials before it are kept in SourceArt/wilderness/wind28_before.json for wind_off. Run it after 890 wind
             (MPC_RD_Wind), 887 data, 920 meadows and 926 scenery, then 944 nanite_wild (the moving materials' Nanite bound) and 869.
             `wind,rebuild` takes the copies off (wind_off), deletes the folder and makes them again (a copy is otherwise kept as made:
             a stage never deletes what the level uses). In play rd.WildWind28 scales the sway (0 still), rd.WildWindDist28 the
             distance past which it stands still, rd.WildWindShadow28 the shadows' rule; its test is 888 wind28 -Light
  wind_off   (PR 8) every entry 977 wind changed given its materials back from wind28_before.json, the generator's WildWindMats28 and
             the packs' collections emptied (the copies are left on disk), the level saved
  forests    (PR 11) SourceArt/wilderness/forests28.json through wild_layers28.apply_forests: in the five forests (pine forests, boreal
             pine forest, taigas, temperate autumn forests, temperate aspen) each entry's forest rule (FRDWildForest28: the trees by
             slope and hollows, the undergrowth near the trees, the logs along the slope, none of the trees in a clearing) and the
             debris and clearings' grass appended as entries of their own (their own density 0, Forest28.added; a run takes the last
             run's away first): Wildlands' fallen trees, branches, stumps, cut wood and rocks, Foliage Meshingun's and Rivervale's leaves
             and stones, Foliage Meshingun's patchy grass. Every mesh is checked to exist and measured (too small, or standing where it
             should lie: refused and said so); the level saved, loaded again and read back; the appended logs' and rocks' meshes made
             Nanite (944's rule). Run it after 887 data (which makes the table again without it), 920 meadows, 926 scenery and
             977 layers; then 977 wind (the new grasses' sway), 944 nanite_wild and 869. In play rd.Forests28 0 (or rd.WildLayers28 0)
             reads none of it: the forests as before (RDList28i.cpp); its test is 888 forest28 -Light
  farms      (PR 9) the farms' rules of SourceArt/wilderness/farms28.json (kept apart from layers28.json): each field crop's layout
             (rows, broadcast, patches) and its density on the generator's WildFarmCrops28 (every name must be a crop of the farms
             biome), the numbers on WildFarmParams28 (the rows' noise and gaps, the broadcast's jitter, the patches, the thinning toward
             a field's edge, the edges' band, the fences' wear, the groups' counts), and the fields' edges' weeds, wildflowers and tall
             grasses: each mesh checked, measured and appended to the farms biome as an entry with no density (the scatter passes it by;
             RDList28g.cpp alone lays it; the entries of a run before taken out first, their materials kept for the same mesh), listed on
             WildFarmEdge28; the level saved. Run it after 887 data, 920 meadows, 926 scenery and 977 layers (887 data writes the
             biomes anew: run this again after it), before 977 wind (which sways its tall grasses), 944 nanite_wild and 869
  farmyard   (PR 9) the farmyard groups: every piece of farms28.json's "pieces" checked and measured (its box), scaled to its kind's
             size, laid down (a tool) or flat (a loose wheel), and the designs of its "designs" made by their rules (the anchor at the
             middle, each item set beside a piece already laid at its kind's gap, the group growing along a direction of its own with a
             spread about it, no two footprints meeting: Python's random seeded by the design's name, so the same every run), written to
             SourceArt/wilderness/farmyard28.json and put on the generator's WildFarmMeshes28 and WildFarmyard28; the level saved. Then
             869 (the packs' meshes new to the wilds). In play rd.Farms28 0 gives the farms as before; the test is 888 farms28 -Light
  meadows    (PR 10) the grasslands', plains' and meadows' entries and groups of SourceArt/wilderness/meadows28.json: every mesh it names
             checked first (one missing: nothing is written); the entries an earlier run appended (FRDWildFoliage.bGateOnly28) taken
             off, the json's appended after every other entry of their biome (as 887 data makes one: its height by the mesh's own, the
             list7 multipliers, slope, sink and cull by kind), each answering to its switch (Gate28 "Grass28" / "Meadows28"), a group's
             members with density 0 (laid only by their groups); the groups' designs drawn offline (seeded by the group's name: members
             by role at a least distance within the design's radius) into the generator's WildGroups28 and written to
             SourceArt/wilderness/groups28_designs.json; then layers28.json's rules and its "gated28" (every gated key must name an
             entry now), the level saved and read back. Run it after 887 data, 920 meadows and 926 scenery (887 data makes the biomes'
             lists anew and takes the appended entries away: run 977 meadows again after it), after 977 layers (or instead: it puts the
             same rules), then 977 wind (the new plants' sway), 944 nanite_wild and 869 (meshes new to the wilds' lists). In play
             rd.Grass28 and rd.Meadows28 (RDList28h.cpp; 0: the wilds as before; rd.WildLayers28 0 lays none of it); its tests are
             888 grass28,meadow28 -Light
  savannah   (PR 12) the savannahs of SourceArt/wilderness/savannah28.json (RDList28j.cpp, rd.Savannah28): its "entries" (more tall and
             short dry grass, two shrubs, two rocks; each mesh checked to exist, the part stops naming any missing) appended to the
             savannahs' foliage as savannah-only entries (bSavannahOnly28: laid only with rd.Savannah28 1), an earlier run's taken out
             first and every savannah-only entry put last (so with the switch 0 no other entry's salt or plants move; a swaying material
             977 wind gave an earlier run's entry of the same mesh kept), and its "rules" (layers28.json's fields with PR 12's near_trails
             and least_group) on each named entry's SavannahLayer28 (bSavannahRule28: the table rd.Savannah28 1 gives the jobs takes it
             instead of Layer28); every key must name an entry. The level saved and the entries read back. 887 data writes the table
             anew and drops them: run it after 887 data, 920 meadows, 926 scenery and 977 layers, then 977 wind (the appended tall
             grasses' sway), 927 collide fix (the new rocks' collision), 944 nanite_wild and 869. Its test is 888 savannah28 -Light;
             offline, RDWildProbe -Savannah28
  jungle     (PR 13) the jungle dressed from SourceArt/wilderness/jungle28.json (every asset it names checked first: the stage stops on
             one missing): its entries (the canopy's trees, palms and bamboo, the understorey, ferns and broadleaf plants, vines, ground
             cover, rocks and logs, chosen by jungle_sheet's pictures) built as 887 data builds a biomes.json row and appended to the
             jungles' foliage (FRDWildFoliage.Jungle28 1, its layer in JungleLayer28; the previous run's taken out first, every other
             entry left where it is), PR 4's forest stand-ins marked (Jungle28 2; its _tropical entries stay on both sides); the rocks',
             logs' and trunks' materials copied under /Game/RandomDungeon/Wild/Jungle28 with MF_RD_JungleMoss28 between their base
             colour and roughness and their inputs (moss on the faces turned up, the foot wet: darker and smoother); the rules (density
             by water, slope, paths and trees: the json's "rules", merged into layers28.json's by wild_layers28.load) put again on every
             biome; the jungle's own swarms (FRDWildSwarm.Jungle28 1); the mist's system, the shafts' mesh and material and their
             numbers (JungleMist28, JungleShaftMesh28, JungleShaftMaterial28, JungleFx28); the level saved, loaded again and read back.
             Run it after 887 data (which writes WildBiomes anew, the dressing with it), 890 (which writes WildSwarms anew), 920
             meadows and 926 scenery, and before 977 layers and 977 wind; then 944 nanite_wild and 869. In play rd.Jungle28 0 lays
             PR 4's jungle (RDList28k.cpp); its test is 888 jungle28 -Light, its offline measure RDWildProbe -Jungle28
  jungle_sheet (PR 13) `977 jungle_sheet <dir>`: each of the dressing's and the stand-ins' meshes pictured alone (a SceneCapture2D 5 km
             over the level's origin) into <dir> as <layer>_<mesh>.png, with index.txt; nothing saved
  blend      (PR 14) the grass's colour from the ground (SourceArt/wilderness/blend28.json): every grass, flower and reed entry of the
             wilds' biomes (no field crop) has each slot's material copied under /Game/RandomDungeon/Wild/Blend28 (the base M28B_<base>_<crc>
             with a Custom node "Blend28" between its base colour and what fed it: lerped toward the instance's custom data 1..3 (the
             ground's colour at its root) by its custom data 4 (the strength; 0 where a component has none: as before) times an eased
             falloff over the lowest B28Band (0.35) of the mesh's height B28HeightCm; the feed found by URDBlend28::BlendBaseColor28: the
             root's pin, the Substrate conversion's Shading Models node or the UE4 legacy function's input, or on a material-attributes
             master through Get / Set Material Attributes nodes, the world position offset (977 wind's) carried; its instances' chain
             copied (<mi>_B28_<crc>) and an instance a mesh height over it (MI28B_<src>_h<cm>_<crc>) with B28HeightCm, B28Band and
             B28Gain), the entry marked bBlend28; written back, WildWindMats28 made again when 977 wind made it (a copy of a swaying
             material sways), the level saved, loaded again and read back. The entries' materials before it are kept in
             SourceArt/wilderness/blend28_before.json for blend_off. Run it after 977 wind (its copies' offset kept) and the stages that
             add grasses (887 data, 920 meadows, 926 scenery, 977 meadows, savannah, jungle, forests, farms); before running 977 wind again,
             run blend_off, then blend after it (977 wind refuses while an entry holds the copies). A base copy is made once and kept:
             after 977 wind,rebuild or a change to the blend's code, run blend,rebuild. Then 944 nanite_wild and 869. `blend,rebuild`
             takes the copies off, deletes the folder and makes them again. In play rd.Blend28 0 stores no root colour (RDList28l.cpp); its test is 888 blend28 -Light. The plan's RVT
             comparison is NOT DONE (the plan says why)
  blend_off  (PR 14) every entry 977 blend marked given its materials back from blend28_before.json and unmarked, WildWindMats28 made again
             when it was made, the level saved (the copies are left on disk)
  pcg        (PR 15) PCG at run time: a graph a layer kind under /Game/RandomDungeon/Wild/PCG28 (PCG_W28_<kind>: RDWildPcgPoints28
             (the chunk's candidates decided by its entries' rules on the field its worker kept, on PCG's workers) -> RDWildPcgSpawn28
             (the plants handed to the chunk's instanced components and near set, on the game thread in slices) -> the output), the
             kinds and graphs on the generator's WildPcgKinds28 / WildPcgGraphs28 (the same order), the level saved and read back.
             The kinds: `977 pcg kinds=grass,flower` (the default, the first round's narrow attempt: the meadows' and grasslands' grass
             and flowers; any of tree, bush, grass, flower, reed, rock, ice, log). A graph kept when it exists (`pcg,rebuild`: made
             again under a new name; the old one left, the level may point at it). The entries of those kinds with a neighbourhood
             rule (PR 3) or debris (PR 11) and the field crops stay with the C++ scatter. Needs the C++ of PR 15 (RD/RDList28m.cpp);
             run it after 887 data and 977 layers (it reads the kinds, not the entries: no order with the others), then 869. In play
             rd.WildPcg28 1 lays them by PCG (0, the default, the C++ scatter); its test is 888 pcg28 -Light, the package's gate
             `package_mistward.ps1 -Config Development -Test -Only pcg28` (-RDWildPcg28Gate)
  pcg_off    (PR 15) the generator's WildPcgKinds28 and WildPcgGraphs28 emptied (rd.WildPcg28 1 then lays nothing by PCG), the level saved
Args: [parts] [rebuild] e.g.  python ue_exec.py 977_improvements28.py layers,trails,decals   |   977_improvements28.py farms,farmyard   |   977_improvements28.py meadows   |   977_improvements28.py savannah   |   977_improvements28.py decals rebuild   |   977_improvements28.py wind   |   977_improvements28.py wind_off   |   977_improvements28.py jungle   |   977_improvements28.py jungle_sheet D:/scratch/j28   |   977_improvements28.py blend   |   977_improvements28.py blend_off   |   977_improvements28.py pcg   |   977_improvements28.py pcg kinds=grass,flower,bush"""
import os, sys, gc, json, zlib, math, random
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib, wild_layers28, wild_decals28, rd_nanite
importlib.reload(wild_layers28)          # (ue_exec keeps a module imported between runs)
importlib.reload(wild_decals28)
importlib.reload(rd_nanite)

MAP = "/Game/RandomDungeon/Maps/brokenspire"
D = "/Game/RandomDungeon/Wild"
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "layers").split(",") if p.strip()]
# (PR 8: `wind,rebuild` a part; PR 7: `decals rebuild` the second argument)
REBUILD = "rebuild" in PARTS or (len(sys.argv) > 2 and sys.argv[2] == "rebuild")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; at = unreal.AssetToolsHelpers.get_asset_tools()
REPORT = []


def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def layers():
    g = generator()
    L28 = wild_layers28.load()
    n = wild_layers28.apply(g, L28["rules"], REPORT, strict=True, gated=L28.get("gated28"), optional=L28.get("_optional", []))          # (PR 10: the switches' gated rules; PR 13: the jungle's keys)
    g.modify(); les.save_current_level()
    # (read from the level as saved: the rules per biome)
    by = {}
    for B in g.get_editor_property("wild_biomes"):
        k = sum(1 for F in B.get_editor_property("foliage") if wild_layers28.layer_any(F.get_editor_property("layer28")))
        if k: by[B.get_editor_property("name")] = k
    nb = sum(1 for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage") if wild_layers28.layer_neigh(F.get_editor_property("layer28")))
    REPORT.append(f"layers: {n} entries ruled ({nb} with a neighbourhood rule), by biome {by}")


# (PR 5: the trails' dirt, the first of these that exists: a path's own texture first, then the packs' dirt grounds; base colour, normal)
TRAIL_TEX = [
    ("/Game/Medieval_Lake_Village/Textures/T_SidePath01_BC", "/Game/Medieval_Lake_Village/Textures/T_SidePath01_N"),
    ("/Game/BefourStudios/RiversideEuropeanVillage/Textures/Tile/GroundDirt/T_GroundDirt_BC", "/Game/BefourStudios/RiversideEuropeanVillage/Textures/Tile/GroundDirt/T_GroundDirt_N"),
    ("/Game/CastleofEternalMist/Textures/Tile/Land/T_Ground_Soil_BaseColor", "/Game/CastleofEternalMist/Textures/Tile/Land/T_Ground_Soil_Normal"),
    ("/Game/PureNature_Meadows/Textures/Surfaces/T_Mud01_a", "/Game/PureNature_Meadows/Textures/Surfaces/T_Mud01_n"),
    ("/Game/Hive_Sherwood/Textures/T_Mud_BC", "/Game/Hive_Sherwood/Textures/T_Mud_N"),
]
# (the opacity: the vertex alpha (the trail's ends) times its edges (U across, ragged by N) times the distance's fade, as a screen-door
# dither moved each frame so the temporal upscaler blends it; 962's dither, which DitherTemporalAA could not replace)
TRAIL_HLSL = """float e = 1.0 - smoothstep(0.30 + 0.35 * N, 1.0, abs(U));
float f = saturate(A) * e * (1.0 - smoothstep(10000.0, 12500.0, Dp));
float2 p = floor(Parameters.SvPosition.xy) + TEMPORAL;
float n = frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453);
return f > n ? 1.0 : -1.0;"""


def sampler_type(t):
    comp = t.get_editor_property("compression_settings"); srgb = t.get_editor_property("srgb")
    if t.get_editor_property("virtual_texture_streaming"):
        if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_NORMAL
        return unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_LINEAR_COLOR
    if comp == unreal.TextureCompressionSettings.TC_NORMALMAP: return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if comp in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE if not srgb else unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE
    if comp == unreal.TextureCompressionSettings.TC_MASKS: return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    return unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if not srgb else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR


def trail_material(temporal=True):
    """M_RD_WildTrail28 built node by node (cleared and built again in place: a deleted material leaves the slots naming it empty)"""
    if not eal.does_directory_exist(D): eal.make_directory(D)
    name = "M_RD_WildTrail28"; path = f"{D}/{name}"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = at.create_asset(name, D, unreal.Material, unreal.MaterialFactoryNew())
    y = [0]
    def n(cls, x=-600, **props):
        y[0] += 110
        e = MEL.create_material_expression(m, cls, x, y[0])
        for k, v in props.items(): e.set_editor_property(k, v)
        return e
    def c(a, ap, b, bp): MEL.connect_material_expressions(a, ap, b, bp)
    def tex(p_, uv, x=-1000, mip=None):
        t_ = unreal.load_asset(p_)
        s = n(unreal.MaterialExpressionTextureSample, x, texture=t_, sampler_type=sampler_type(t_), sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        if mip is not None:
            s.set_editor_property("mip_value_mode", unreal.TextureMipValueMode.TMVM_MIP_LEVEL); s.set_editor_property("const_mip_value", mip)
        c(uv, "", s, "UVs"); return s
    bc, nm = next(((b_, n_) for b_, n_ in TRAIL_TEX if eal.does_asset_exist(b_) and eal.does_asset_exist(n_)), (None, None))
    if not bc: raise RuntimeError("977 trails: none of TRAIL_TEX's textures exists")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", False)
    # (the coordinates from the world's position, a repeat every 3 m: the procedural mesh keeps its UVs at half precision (887's ground))
    wpos = n(unreal.MaterialExpressionWorldPosition, -1700)
    wxy = n(unreal.MaterialExpressionComponentMask, -1600, r=True, g=True, b=False, a=False); c(wpos, "", wxy, "")
    uv = n(unreal.MaterialExpressionDivide, -1500); c(wxy, "", uv, "A"); uv.set_editor_property("const_b", 300.0)
    det = tex(bc, uv); avg = tex(bc, uv, mip=12); nrm = tex(nm, uv)
    # (the detail as brightness against the texture's own average, as the ground's; the hue the dirt's own, drawn a third toward the
    # ground's tint the ribbon copied from the drawn ground's vertices, so a trail is earth of its region)
    w3 = n(unreal.MaterialExpressionConstant3Vector, -900, constant=unreal.LinearColor(0.30, 0.59, 0.11, 1.0))
    lum = n(unreal.MaterialExpressionDotProduct, -800); c(det, "", lum, "A"); c(w3, "", lum, "B")
    lua = n(unreal.MaterialExpressionDotProduct, -800); c(avg, "", lua, "A"); c(w3, "", lua, "B")
    lmx = n(unreal.MaterialExpressionMax, -700); c(lua, "", lmx, "A"); lmx.set_editor_property("const_b", 0.01)
    ratio = n(unreal.MaterialExpressionDivide, -600); c(lum, "", ratio, "A"); c(lmx, "", ratio, "B")
    rcl = n(unreal.MaterialExpressionClamp, -500, min_default=0.4, max_default=1.8); c(ratio, "", rcl, "")
    vc = n(unreal.MaterialExpressionVertexColor, -900)
    tint = n(unreal.MaterialExpressionComponentMask, -800, r=True, g=True, b=True, a=False); c(vc, "", tint, "")
    hue = n(unreal.MaterialExpressionLinearInterpolate, -500, const_alpha=0.7); c(tint, "", hue, "A"); c(avg, "RGB", hue, "B")
    dark = n(unreal.MaterialExpressionMultiply, -400); c(hue, "", dark, "A"); dark.set_editor_property("const_b", 0.82)
    base = n(unreal.MaterialExpressionMultiply, -300); c(dark, "", base, "A"); c(rcl, "", base, "B")
    MEL.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    flat = n(unreal.MaterialExpressionConstant3Vector, -500, constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0))
    nl_ = n(unreal.MaterialExpressionLinearInterpolate, -300, const_alpha=0.6); c(flat, "", nl_, "A"); c(nrm, "RGB", nl_, "B")
    MEL.connect_material_property(nl_, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(n(unreal.MaterialExpressionConstant, -300, r=0.95), "", unreal.MaterialProperty.MP_ROUGHNESS)
    # (the opacity mask)
    mu = n(unreal.MaterialExpressionMultiply, -1300); c(wxy, "", mu, "A"); mu.set_editor_property("const_b", 1.0 / 450.0)
    mac = tex("/Engine/EngineMaterials/T_Default_MacroVariation", mu, x=-1100)
    uv0 = n(unreal.MaterialExpressionTextureCoordinate, -1100, coordinate_index=0)
    u = n(unreal.MaterialExpressionComponentMask, -1000, r=True, g=False, b=False, a=False); c(uv0, "", u, "")
    # (the vertex colour's first output is its RGB in 5.9: the alpha is its own output "A", a mask of the first fails to compile)
    dp = n(unreal.MaterialExpressionPixelDepth, -800)
    cu = n(unreal.MaterialExpressionCustom, -300)
    cu.set_editor_property("code", TRAIL_HLSL.replace("TEMPORAL", "float2(View.StateFrameIndexMod8 * 7.0, View.StateFrameIndexMod8 * 13.0)" if temporal else "float2(0.0, 0.0)"))
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    ins = []
    for nm_ in ("A", "U", "N", "Dp"):
        ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm_); ins.append(ci)
    cu.set_editor_property("inputs", ins)
    c(vc, "A", cu, "A"); c(u, "", cu, "U"); c(mac, "R", cu, "N"); c(dp, "", cu, "Dp")
    MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    m.set_editor_property("opacity_mask_clip_value", 0.0)
    MEL.recompile_material(m); eal.save_loaded_asset(m)
    st = MEL.get_statistics(m)
    REPORT.append(f"{name}: {bc.split('/')[-1]}, {st.num_pixel_shader_instructions} pixel instructions, {st.num_samplers} samplers, temporal dither {temporal}")
    return m, st.num_pixel_shader_instructions


def trails():
    g = generator()
    m, ni = trail_material(True)
    if ni <= 0:
        # (the frame's index not taken in a custom node: the same dither still each frame)
        REPORT.append("trails: the temporal dither gave 0 instructions; built again without it")
        m, ni = trail_material(False)
    if ni <= 0: raise RuntimeError("977 trails: M_RD_WildTrail28 compiled to 0 instructions (see the log)")
    g.set_editor_property("wild_trail_material28", m)
    g.modify(); les.save_current_level()
    got = g.get_editor_property("wild_trail_material28")
    if not got or got.get_path_name() != m.get_path_name(): raise RuntimeError("977 trails: WildTrailMaterial28 read back other than set")
    REPORT.append(f"trails: WildTrailMaterial28 {got.get_path_name()}")


def decals():
    g = generator()
    n = wild_decals28.apply(g, REPORT, rebuild=REBUILD)
    g.modify(); les.save_current_level()
    # (read from the level as saved: each kind's material and placement)
    REPORT.append("decals: saved: " + ", ".join(f"{d.get_editor_property('name')}={d.get_editor_property('at')}:{'yes' if d.get_editor_property('material') else 'NO MATERIAL'}"
                                         for d in g.get_editor_property("wild_decals28")) + f" ({n})")


# ================================================================================================ PR 8: the wind
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
WIND_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "wind28.json")
BEFORE_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "wind28_before.json")
WILD = "/Game/RandomDungeon/Wild"
W28 = WILD + "/Wind28"
PLANTS = ("tree", "bush", "grass", "flower", "reed", "crop")
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
PROF_TAG = {"tree": "t", "grass": "g", "plant": "p"}
# (the sway: P the vertex's world position, W its offset from the instance's pivot in the world's axes, T the time, S the wind
# (Strength x Sway28), D the way it blows; a tree (Kind 0) bent by (h / RefH)^1.5 up to 3 x RefH, a grass or plant (Kind 1) by
# saturate(h / RefH)^1.5; the bend leans along the wind and a little across it, eased down by the square of the bend over twice the
# height (the vertex keeps about its distance from the pivot); gust fronts 24 m apart travel downwind at about 6.5 m/s; the leaves
# flutter by their own place; every offset at most MaxO (the materials' Nanite bound is 200 cm))
SWAY_HLSL = r"""float s = max(S, 0.0);
float2 dd = D.xy;
float dl = length(dd);
dd = dl > 0.01 ? dd / dl : float2(1.0, 0.0);
float2 cr = float2(-dd.y, dd.x);
float3 pv = P - W;
float ph = frac(dot(pv.xy, float2(0.000131, 0.000173))) * 6.2832;
float h = max(W.z, 0.0);
float r = h / max(RefH, 1.0);
float wt = Kind > 0.5 ? pow(saturate(r), 1.5) : pow(min(r, 3.0), 1.5);
float gf = 0.5 + 0.5 * sin(dot(pv.xy, dd) * 0.0026 - T * 1.7 + ph * 0.15);
float amp = (1.0 - 0.5 * Gust) + Gust * gf;
float osc = 0.62 + 0.38 * sin(T * Freq + ph);
float b = Bend * s * amp * osc * wt;
float c = Bend * s * amp * wt * 0.22 * sin(T * Freq * 1.37 + ph * 2.0);
float3 o = float3(dd * b + cr * c, 0.0);
o.z = -(b * b + c * c) / (2.0 * max(h, 10.0));
float a = T * (6.0 + 2.0 * Freq) + dot(W, float3(0.013, 0.017, 0.011)) + ph;
float fl = Flutter * s * saturate(r * 2.0) * (0.5 + 0.5 * amp);
o += fl * float3(sin(a), sin(a * 1.31 + 1.0), 0.6 * sin(a * 0.73 + 2.0));
float L = length(o);
o *= L > MaxO ? MaxO / L : 1.0;
return o;"""
PARAMS = (("W28Bend", 0.0), ("W28RefH", 1000.0), ("W28Freq", 1.0), ("W28Gust", 0.5), ("W28Flutter", 0.0), ("W28Kind", 0.0))


def pkg(o):
    return o.get_path_name().split(".")[0]


def crc(s):
    return f"{zlib.crc32(s.encode('utf-8')) & 0xffff:04x}"


def is_ours(m):
    """a copy of ours (Wind28) or 890's swaying grass (<mi>_Wind in the wilds' folder): never a source"""
    if not m: return False
    p = m.get_path_name()
    return p.startswith(W28 + "/") or (p.startswith(WILD + "/") and m.get_name().endswith("_Wind"))


def mesh_slots(m):
    return [s.get_editor_property("material_interface") for s in m.get_editor_property("static_materials")]


def height_cm(F, m):
    """the plant's height as laid: its mesh's top over its pivot times its mean scale"""
    bb = m.get_bounding_box()
    return max(1.0, bb.max.z) * 0.5 * (F.get_editor_property("scale_min") + F.get_editor_property("scale_max"))


def profile_of(bn, F, m, cfg):
    k = str(F.get_editor_property("kind"))
    if k == "tree": return "tree"
    if m.get_name() in cfg["short_grass"]: return None
    h = height_cm(F, m)
    if bn == "jungles" and k in ("grass", "bush", "reed") and h >= cfg["jungle_plant_cm"]: return "plant"
    if k in ("grass", "reed") and h >= cfg["tall_cm"]: return "grass"
    return None


def load_before():
    if os.path.exists(BEFORE_JSON):
        return json.load(open(BEFORE_JSON, encoding="utf-8"))
    return {"_doc": "977 wind's record (the list of 2026-12-14, PR 8): each changed entry's materials before it ('<biome>|<index>|<mesh>': its Materials, '' an empty slot), for 977 wind_off", "entries": {}}


def save_before(d):
    with open(BEFORE_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump(d, f, indent=1, ensure_ascii=False, sort_keys=True); f.write("\n")


AR = None
DEP_OPT = None


def pack_mpcs(base, packs):
    """the packs' wind collections a base material reads (its package's hard dependencies, through its functions and layers, 5 deep):
    {collection path: its asset name}"""
    global AR, DEP_OPT
    if AR is None:
        AR = unreal.AssetRegistryHelpers.get_asset_registry()
        DEP_OPT = unreal.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True,
                                                         include_searchable_names=False, include_soft_management_references=False,
                                                         include_hard_management_references=False)
    found, seen, todo = {}, set(), [(pkg(base), 0)]
    while todo:
        p, d = todo.pop()
        if p in seen: continue
        seen.add(p)
        for dep in AR.get_dependencies(p, DEP_OPT) or []:
            ds = str(dep)
            if not ds.startswith("/Game/"): continue
            nm = ds.rsplit("/", 1)[-1]
            cls = ""
            try:
                ads = AR.get_assets_by_package_name(ds) or []
                cls = str(ads[0].asset_class_path.asset_name) if ads else ""
            except Exception:
                pass
            if cls == "MaterialParameterCollection":
                if nm in packs: found[ds] = nm
            elif d < 5 and cls.startswith("Material"):
                todo.append((ds, d + 1))
    return found


def ensure_mpc(g):
    """MPC_RD_Wind (890's) with Sway28 (the switch, 1) and Dir28 (the way, +X) beside its Strength; 890's own kept as they are"""
    mp = f"{WILD}/MPC_RD_Wind"
    if not EAL.does_asset_exist(mp): raise RuntimeError("977 wind: no MPC_RD_Wind (890 wind makes it: run it first)")
    mpc = unreal.load_asset(mp)
    sps = list(mpc.get_editor_property("scalar_parameters")); vps = list(mpc.get_editor_property("vector_parameters"))
    sn = {str(s.get_editor_property("parameter_name")) for s in sps}; vn = {str(v.get_editor_property("parameter_name")) for v in vps}
    if "Strength" not in sn: raise RuntimeError("977 wind: MPC_RD_Wind has no Strength (890 wind makes it)")
    ch = []
    if "Sway28" not in sn:
        sp = unreal.CollectionScalarParameter(); sp.set_editor_property("parameter_name", "Sway28"); sp.set_editor_property("default_value", 1.0)
        mpc.set_editor_property("scalar_parameters", sps + [sp]); ch.append("Sway28")
    if "Dir28" not in vn:
        vp = unreal.CollectionVectorParameter(); vp.set_editor_property("parameter_name", "Dir28"); vp.set_editor_property("default_value", unreal.LinearColor(1.0, 0.0, 0.0, 0.0))
        mpc.set_editor_property("vector_parameters", vps + [vp]); ch.append("Dir28")
    if ch: EAL.save_loaded_asset(mpc, only_if_is_dirty=False)
    if g.get_editor_property("wind_collection") != mpc: g.set_editor_property("wind_collection", mpc)
    REPORT.append("wind: MPC_RD_Wind " + (f"given {', '.join(ch)}" if ch else "had Sway28 and Dir28"))
    return mpc


def sway_graph(m, mpc, cfg):
    """our world position offset in a copy of a base: the Custom node and its inputs (each node's desc 'rdw28'); a material-attributes
    master takes it through a Set Material Attributes node after its own attributes"""
    x0, y0 = -3200, 2600
    def n(cls, dx, dy, **pr):
        e = MEL.create_material_expression(m, cls, x0 + dx, y0 + dy)
        for k, v in pr.items(): e.set_editor_property(k, v)
        try: e.set_editor_property("desc", "rdw28")
        except Exception: pass
        return e
    wp = n(unreal.MaterialExpressionWorldPosition, 0, 0)
    wp.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    lp = n(unreal.MaterialExpressionLocalPosition, 0, 120)
    tv = n(unreal.MaterialExpressionTransform, 220, 120)
    tv.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    tv.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    MEL.connect_material_expressions(lp, "", tv, "")
    tm = n(unreal.MaterialExpressionTime, 0, 240)
    st = n(unreal.MaterialExpressionCollectionParameter, 0, 360, collection=mpc, parameter_name="Strength")
    sw = n(unreal.MaterialExpressionCollectionParameter, 0, 480, collection=mpc, parameter_name="Sway28")
    s = n(unreal.MaterialExpressionMultiply, 220, 420)
    MEL.connect_material_expressions(st, "", s, "A"); MEL.connect_material_expressions(sw, "", s, "B")
    dr = n(unreal.MaterialExpressionCollectionParameter, 0, 600, collection=mpc, parameter_name="Dir28")
    cu = n(unreal.MaterialExpressionCustom, 600, 600)
    cu.set_editor_property("code", SWAY_HLSL)
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cu.set_editor_property("description", "Wind28")
    names = ["P", "W", "T", "S", "D"] + [nm[3:] for nm, _ in PARAMS] + ["MaxO"]
    ins = []
    for nm in names:
        ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); ins.append(ci)
    cu.set_editor_property("inputs", ins)
    for src, nm in ((wp, "P"), (tv, "W"), (tm, "T"), (s, "S"), (dr, "D")):
        MEL.connect_material_expressions(src, "", cu, nm)
    for i, (nm, dv) in enumerate(PARAMS):
        sp = n(unreal.MaterialExpressionScalarParameter, 0, 720 + 120 * i, parameter_name=nm, default_value=dv)
        try: sp.set_editor_property("group", "Wind28")
        except Exception: pass
        MEL.connect_material_expressions(sp, "", cu, nm[3:])
    mo = n(unreal.MaterialExpressionConstant, 0, 720 + 120 * len(PARAMS), r=float(cfg["max_offset_cm"]))
    MEL.connect_material_expressions(mo, "", cu, "MaxO")
    if m.get_editor_property("use_material_attributes"):
        before = unreal.RDWind28.root_attributes28(m)
        sma = n(unreal.MaterialExpressionSetMaterialAttributes, 1000, 0)
        if not unreal.RDWind28.set_attributes_wpo28(m, sma, cu):
            raise RuntimeError(f"977 wind: {m.get_name()}'s attributes ({before!r}) not given the offset")
    else:
        MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)


BASES = {}          # base path -> the copy (or None: not copied)
STATS = {"bases_made": 0, "bases_kept": 0, "instances": 0, "errors": []}


def base_copy(base, mpc, cfg):
    bp = base.get_path_name()
    if bp in BASES: return BASES[bp]
    dst = f"{W28}/M28W_{base.get_name()}_{crc(bp)}"
    c = None; made = False
    try:
        if EAL.does_asset_exist(dst):
            c = unreal.load_asset(dst); STATS["bases_kept"] += 1
        else:
            if not bp.startswith("/Game/"): raise RuntimeError("not the project's")
            c = EAL.duplicate_asset(pkg(base), dst); made = True
            sway_graph(c, mpc, cfg)
            STATS["bases_made"] += 1
        c.set_editor_property("used_with_instanced_static_meshes", True)
        # (944's rule on a moving material: Nanite's bounds grown by its largest offset; ours is clamped to max_offset_cm under it)
        c.set_editor_property("max_world_position_offset_displacement", float(cfg["bound_cm"]))
        errs = MEL.recompile_material(c) or []
        if errs: STATS["errors"].append(f"{c.get_name()}: {list(errs)[:3]}")
        EAL.save_loaded_asset(c, only_if_is_dirty=False)
    except Exception as e:
        STATS["errors"].append(f"{base.get_name()}: {e}")
        # (a copy whose sway failed half made is deleted: a rerun would find it and keep a base with no sway (PR #269's review))
        if made and EAL.does_asset_exist(dst):
            try: EAL.delete_asset(dst)
            except Exception as e2: STATS["errors"].append(f"{dst}: not deleted ({e2})")
        c = None
    BASES[bp] = c
    return c


COPIES = {}


def chain_copy(mi, base_new, tag):
    """a material instance copied onto our base, each parent instance copied too (890 copied only the last one: its parents' values
    were lost); None if the chain is not of constant instances"""
    key = (mi.get_path_name(), tag)
    if key in COPIES: return COPIES[key]
    if not isinstance(mi, unreal.MaterialInstanceConstant): return None
    par = mi.get_editor_property("parent")
    pc = base_new if (par is None or isinstance(par, unreal.Material)) else chain_copy(par, base_new, tag)
    if pc is None: return None
    dst = f"{W28}/{mi.get_name()}_W28{tag}_{crc(mi.get_path_name())}"
    c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else EAL.duplicate_asset(pkg(mi), dst)
    if not c: return None
    if c.get_editor_property("parent") != pc: MEL.set_material_instance_parent(c, pc)
    EAL.save_loaded_asset(c, only_if_is_dirty=False)
    COPIES[key] = c; STATS["instances"] += 1
    return c


def top_instance(src, base_new, tag):
    """the slot's own instance on our base: its instance chain copied, or an instance of ours over a bare base"""
    if isinstance(src, unreal.MaterialInstance): return chain_copy(src, base_new, tag)
    key = (src.get_path_name(), tag)
    if key in COPIES: return COPIES[key]
    nm = f"MI28W_{src.get_name()}_{tag}_{crc(src.get_path_name())}"
    dst = f"{W28}/{nm}"
    if EAL.does_asset_exist(dst): c = unreal.load_asset(dst)
    else: c = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nm, W28, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if c.get_editor_property("parent") != base_new: MEL.set_material_instance_parent(c, base_new)
    EAL.save_loaded_asset(c, only_if_is_dirty=False)
    COPIES[key] = c; STATS["instances"] += 1
    return c


def leafy(src):
    """leaves: a masked or two-sided material (the trees' cards, the grasses' blades)"""
    b = src.get_base_material()
    try: two = bool(b.get_editor_property("two_sided"))
    except Exception: two = False
    return rd_nanite.blend_of(src) == unreal.BlendMode.BLEND_MASKED or two


PARAMS_SET = set()


def set_params(c, src, p, cfg):
    if (c.get_path_name(), p) in PARAMS_SET: return
    PARAMS_SET.add((c.get_path_name(), p))
    pr = cfg["profiles"][p]
    fl = pr["flutter_cm"] if (p != "tree" or leafy(src)) else pr.get("bark_flutter_cm", 0.0)
    vals = {"W28Bend": pr["bend_cm"], "W28RefH": pr["ref_h_cm"], "W28Freq": pr["freq"], "W28Gust": pr["gust"], "W28Flutter": fl, "W28Kind": 0.0 if p == "tree" else 1.0}
    for k, v in vals.items(): MEL.set_material_instance_scalar_parameter_value(c, k, float(v))
    EAL.save_loaded_asset(c, only_if_is_dirty=False)


FADED = {}


def faded(src, cfg):
    """a driven slot whose instance fades the pack's wind out nearer than wind28.json's pack_fade: an instance of ours over it with the
    distance raised (w28b: the pines' wind faded out at 9.4 m, their bark's at 0); else the slot as it is"""
    want = cfg.get("pack_fade") or {}
    if not want or not isinstance(src, unreal.MaterialInstance): return src
    key = src.get_path_name()
    if key in FADED: return FADED[key]
    b = src.get_base_material()
    have = {str(n) for n in MEL.get_scalar_parameter_names(b)} if b else set()
    low = {}
    for pn, v in want.items():
        if pn not in have: continue
        cur = MEL.get_material_instance_scalar_parameter_value(src, pn)
        if cur < float(v): low[pn] = (cur, float(v))
    if not low: FADED[key] = src; return src
    nm = f"MI28F_{src.get_name()}_{crc(key)}"; dst = f"{W28}/{nm}"
    c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(nm, W28, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if c.get_editor_property("parent") != src: MEL.set_material_instance_parent(c, src)
    for pn, (cur, v) in low.items(): MEL.set_material_instance_scalar_parameter_value(c, pn, v)
    EAL.save_loaded_asset(c, only_if_is_dirty=False)
    STATS["instances"] += 1
    REPORT.append(f"wind: {src.get_name()} faded nearer: " + ", ".join(f"{pn} {cur:g} -> {v:g}" for pn, (cur, v) in low.items()))
    FADED[key] = c
    return c


def swaying_set(g):
    """every material of the wilds' plants that moves its vertices, as the entries lay them (an entry's own, else its mesh's)"""
    out = {}
    for B in g.get_editor_property("wild_biomes"):
        for F in B.get_editor_property("foliage"):
            m = F.get_editor_property("mesh")
            if not m or str(F.get_editor_property("kind")) not in PLANTS: continue
            ov = list(F.get_editor_property("materials")); sm = mesh_slots(m)
            for i, s in enumerate(sm):
                x = ov[i] if i < len(ov) and ov[i] else s
                if x and rd_nanite.moves_vertices(x): out[x.get_path_name()] = x
    return list(out.values())


def wind():
    cfg = json.load(open(WIND_JSON, encoding="utf-8"))
    # (PR #275's review: over 977 blend's copies, wind would record them as the materials before and copy them to sway twice)
    for B_ in generator().get_editor_property("wild_biomes"):
        for F_ in B_.get_editor_property("foliage"):
            if F_.get_editor_property("blend28") or any(m_ and "/Wild/Blend28/" in m_.get_path_name() for m_ in (F_.get_editor_property("materials") or [])):
                raise RuntimeError("977 wind: an entry holds 977 blend's copies (%s): run 977 blend_off first, then wind, then blend"
                                   % F_.get_editor_property("mesh").get_name())
    if REBUILD:
        wind_off()
        if EAL.does_directory_exist(W28) and not EAL.delete_directory(W28):
            raise RuntimeError(f"977 wind rebuild: {W28} not deleted (an asset in use?): the old copies would stay")
        REPORT.append("wind: rebuild: the copies taken off and deleted")
    g = generator()
    mpc = ensure_mpc(g)
    before = load_before()
    bios = list(g.get_editor_property("wild_biomes"))
    # (the meshes that sway and their profile: from the listed biomes, the first found)
    prof = {}
    for B in bios:
        bn = str(B.get_editor_property("name"))
        if bn not in cfg["biomes"]: continue
        for F in B.get_editor_property("foliage"):
            m = F.get_editor_property("mesh")
            if not m or str(F.get_editor_property("kind")) not in PLANTS: continue
            p = profile_of(bn, F, m, cfg)
            if p and pkg(m) not in prof: prof[pkg(m)] = p
    # (each entry of those meshes in every biome: its materials as they were before any of ours (recorded when it has none of ours)
    # are its sources, a slot with none its mesh's own)
    plan = []
    for bi, B in enumerate(bios):
        bn = str(B.get_editor_property("name"))
        for fi, F in enumerate(B.get_editor_property("foliage")):
            m = F.get_editor_property("mesh")
            if not m or pkg(m) not in prof: continue
            key = f"{bn}|{fi}|{pkg(m)}"
            cur = [x.get_path_name() if x else "" for x in F.get_editor_property("materials")]
            if not any(c_.startswith(W28 + "/") for c_ in cur): before["entries"][key] = cur
            rec = before["entries"].get(key, cur)
            ov = [unreal.load_asset(p_) if p_ else None for p_ in rec]
            sm = mesh_slots(m)
            srcs = [(ov[i] if i < len(ov) and ov[i] and not is_ours(ov[i]) else s) for i, s in enumerate(sm)]
            plan.append((bi, fi, key, srcs, prof[pkg(m)], m))
    save_before(before)      # (written before anything changes: wind_off can always put it back)
    # (each slot: driven (its base reads a pack's wind: left), copied, or left; a mesh with a driven slot keeps its other slots)
    kinds, driven, new_of = {}, {}, {}
    for bi, fi, key, srcs, p, m in plan:
        cls = []
        for s in srcs:
            b = s.get_base_material() if s else None
            if not b: cls.append("none"); continue
            bp = b.get_path_name()
            if bp not in kinds:
                mp = pack_mpcs(b, cfg["packs"])
                kinds[bp] = ("driven", mp) if (mp and rd_nanite.moves_vertices(b)) else ("copy", None)
            cls.append(kinds[bp][0])
            if kinds[bp][0] == "driven": driven.update(kinds[bp][1])
        new = []
        for s, k in zip(srcs, cls):
            if k == "driven": new.append(faded(s, cfg)); continue
            if k != "copy" or "driven" in cls: new.append(s); continue
            bn_ = base_copy(s.get_base_material(), mpc, cfg)
            c = top_instance(s, bn_, PROF_TAG[p]) if bn_ else None
            if c: set_params(c, s, p, cfg)
            new.append(c or s)
        new_of[(bi, fi)] = (new, srcs, key, p, cls)
    # (written back: each entry into its biome's list, each list into the biome, the biomes into the generator (a struct read out of
    # a list is a copy: 890's wind wrote nothing back until the list of 2026-11-11))
    by_prof, n_set, n_back = {}, 0, 0
    for bi, B in enumerate(bios):
        fol = list(B.get_editor_property("foliage")); ch = False
        for fi, F in enumerate(fol):
            if (bi, fi) not in new_of:
                # (a mesh dropped from the sway (a biome taken off the list, tall_cm raised) keeps our copies unless they are taken off
                # here: its recorded materials, or none (its mesh's own) (PR #269's review))
                cur = [x for x in F.get_editor_property("materials") if x]
                if any(x.get_path_name().startswith(W28 + "/") for x in cur):
                    mm = F.get_editor_property("mesh")
                    key = f"{str(B.get_editor_property('name'))}|{fi}|{pkg(mm) if mm else '-'}"
                    rec = before["entries"].get(key, [])
                    F.set_editor_property("materials", [unreal.load_asset(p_) if p_ else None for p_ in rec])
                    fol[fi] = F; ch = True; n_back += 1
                continue
            new, srcs, key, p, cls = new_of[(bi, fi)]
            rec = before["entries"].get(key, [])
            if all(a == b_ for a, b_ in zip(new, srcs)):
                out = [unreal.load_asset(p_) if p_ else None for p_ in rec]
            else:
                out = new
                n_set += 1; by_prof[p] = by_prof.get(p, 0) + 1
            F.set_editor_property("materials", out); fol[fi] = F; ch = True
        if ch: B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    # (the packs' collections and their numbers as made: the intensity's default, the way's if it is one (a unit-ish vector))
    mpcs, lines = [], []
    for path, nm in sorted(driven.items()):
        c = unreal.load_asset(path)
        if not c: continue
        pk = cfg["packs"][nm]
        sv = {str(x.get_editor_property("parameter_name")): x.get_editor_property("default_value") for x in c.get_editor_property("scalar_parameters")}
        vv = {str(x.get_editor_property("parameter_name")): x.get_editor_property("default_value") for x in c.get_editor_property("vector_parameters")}
        if pk["intensity"] not in sv: STATS["errors"].append(f"{path}: no {pk['intensity']!r} (has {sorted(sv)})"); continue
        dname = "-"
        dv = vv.get(pk.get("dir") or "")
        if dv is not None and 0.5 <= (dv.r ** 2 + dv.g ** 2 + dv.b ** 2) ** 0.5 <= 1.5: dname = pk["dir"]
        mpcs.append(c); lines.append(f"{pk['intensity']}|{float(sv[pk['intensity']]):.4f}|{dname}")
    g.set_editor_property("wild_wind_pack_mpcs28", mpcs)
    g.set_editor_property("wild_wind_pack_params28", lines)
    g.set_editor_property("wild_wind_pack_ref28", float(cfg["pack_ref"]))
    g.set_editor_property("wild_wind_pack_max28", float(cfg["pack_max"]))
    sw = swaying_set(g)
    g.set_editor_property("wild_wind_mats28", sw)
    g.modify(); les.save_current_level()
    REPORT.append(f"wind: {len(prof)} meshes sway ({sorted(set(prof.values()))}), {n_set} entries given copies {by_prof}, {n_back} given back, "
                  f"{STATS['bases_made']} bases made and {STATS['bases_kept']} kept, {STATS['instances']} instances; driven: "
                  + "; ".join(f"{p_.rsplit('/', 1)[-1]} {l_}" for p_, l_ in zip([x.get_path_name() for x in mpcs], lines))
                  + f"; {len(sw)} swaying materials")
    for bp, (k, _x) in sorted(kinds.items()): REPORT.append(f"wind: base {bp.rsplit('/', 1)[-1].split('.')[0]}: {k}")
    if STATS["errors"]: REPORT.append("wind: ERRORS " + " | ".join(STATS["errors"]))
    read_back(cfg)


def read_back(cfg):
    """the level loaded again: what it holds (each listed biome's entries with our copies, the swaying materials, the packs)"""
    try: les.load_level(MAP)
    except Exception as e: REPORT.append(f"wind: the level not loaded again ({e}): read from the open one")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    by = {}
    for B in g.get_editor_property("wild_biomes"):
        bn = str(B.get_editor_property("name"))
        k = sum(1 for F in B.get_editor_property("foliage") if any(x and x.get_path_name().startswith(W28 + "/") for x in F.get_editor_property("materials")))
        if k: by[bn] = k
    REPORT.append(f"wind: read back: entries with our sway by biome {by}; {len(g.get_editor_property('wild_wind_mats28'))} swaying materials; packs "
                  + ", ".join(f"{x.get_name()} {l_}" for x, l_ in zip(g.get_editor_property("wild_wind_pack_mpcs28"), g.get_editor_property("wild_wind_pack_params28")))
                  + f"; listed biomes without: {[b for b in cfg['biomes'] if b not in by]}")


def forests():
    """PR 11: forests28.json on the five forests' entries (Forest28) and their appended debris and clearings' grass, the level saved and
    loaded again and read back; then the appended logs' and rocks' meshes made Nanite by 944 nanite_wild's rule (plain Nanite unless a
    material is see-through or moves its vertices, which 944 bounds first: those are left to it and said so)"""
    g = generator()
    cfg = wild_layers28.load_forests()
    wild_layers28.apply_forests(g, cfg, REPORT, strict=True)
    g.modify(); les.save_current_level()
    try: les.load_level(MAP)
    except Exception as e: REPORT.append(f"forests: the level not loaded again ({e}): read from the open one")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    want = set(b.lower() for b in cfg["biomes"])
    by, outside = {}, []
    for B in g.get_editor_property("wild_biomes"):
        bn = str(B.get_editor_property("name"))
        on = [F for F in B.get_editor_property("foliage") if wild_layers28.forest_on(F)]
        if not on: continue
        if bn.lower() not in want: outside.append(bn)
        by[bn] = f"{len(on)} ruled, {sum(1 for F in on if wild_layers28.forest_added(F))} appended, {sum(1 for F in on if F.get_editor_property('forest28').get_editor_property('debris'))} debris"
    REPORT.append(f"forests: read back {by}" + (f"; OUTSIDE THE FORESTS {outside}" if outside else "") + f"; forest biomes without: {[b for b in cfg['biomes'] if b not in by]}")
    if outside: raise RuntimeError(f"forests: rules outside the five forests {outside}")
    # (the new logs and rocks Nanite, by 944's rule)
    made, already, left = [], 0, []
    seen = set()
    for B in g.get_editor_property("wild_biomes"):
        for F in B.get_editor_property("foliage"):
            if not wild_layers28.forest_added(F) or str(F.get_editor_property("kind")) not in ("log", "rock"): continue
            m = F.get_editor_property("mesh")
            if not m or m.get_path_name() in seen: continue
            seen.add(m.get_path_name())
            mats = [s.get_editor_property("material_interface") for s in m.get_editor_property("static_materials")] + [x for x in F.get_editor_property("materials") if x]
            if not m.get_path_name().startswith("/Game/") or rd_nanite.see_through(mats) or any(x and rd_nanite.moves_vertices(x) for x in mats):
                left.append(m.get_name()); continue
            ns = m.get_editor_property("nanite_settings")
            if ns.enabled: already += 1; continue
            ns.set_editor_property("enabled", True)
            try: ns.set_editor_property("shape_preservation", rd_nanite.shape_of(False))
            except Exception: pass
            m.set_editor_property("nanite_settings", ns)
            eal.save_loaded_asset(m, only_if_is_dirty=False)
            if m.get_editor_property("nanite_settings").enabled: made.append(m.get_name())
            else: left.append(m.get_name() + " (not taken)")
    REPORT.append(f"forests: Nanite made {made}, {already} already; left to 944 nanite_wild {left}")


def wind_off():
    g = generator()
    before = load_before()
    bios = list(g.get_editor_property("wild_biomes")); n, lost = 0, 0
    for bi, B in enumerate(bios):
        bn = str(B.get_editor_property("name"))
        fol = list(B.get_editor_property("foliage")); ch = False
        for fi, F in enumerate(fol):
            m = F.get_editor_property("mesh")
            cur = [x.get_path_name() if x else "" for x in F.get_editor_property("materials")]
            if not m or not any(c_.startswith(W28 + "/") for c_ in cur): continue
            rec = before["entries"].get(f"{bn}|{fi}|{pkg(m)}")
            if rec is None: rec = [("" if c_.startswith(W28 + "/") else c_) for c_ in cur]; lost += 1
            F.set_editor_property("materials", [unreal.load_asset(p_) if p_ else None for p_ in rec]); fol[fi] = F; ch = True; n += 1
        if ch: B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    g.set_editor_property("wild_wind_mats28", [])
    g.set_editor_property("wild_wind_pack_mpcs28", [])
    g.set_editor_property("wild_wind_pack_params28", [])
    g.modify(); les.save_current_level()
    REPORT.append(f"wind_off: {n} entries given their materials back ({lost} with no record: the mesh's own), the swaying set and the packs emptied")


# ================================================================================================ PR 10: grasslands and meadows
MEADOWS_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "meadows28.json")
DESIGNS_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "groups28_designs.json")
BIOMES_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "biomes.json")
CULL10 = {"tree": 110000, "ice": 110000, "rock": 60000, "bush": 25000, "log": 20000, "grass": 6000, "flower": 5000, "reed": 9000, "crop": 7000}          # (887's CULL)
GATES10 = ("Grass28", "Meadows28")


def m10_mesh(path):
    m = unreal.load_asset(path)
    return m if isinstance(m, unreal.StaticMesh) else None


def m10_height(m):
    bb = m.get_bounding_box()
    return max(1.0, bb.max.z - bb.min.z)


def m10_entry(path, kind, dens, hm, flags, row, L7):
    """a foliage entry as 887 data makes one (its scale from the mesh's own height, list7's multipliers, slope, sink and cull by kind),
    answering to its switch"""
    DENS = L7.get("density", {}); SCALE = L7.get("scale", {})
    m = m10_mesh(path); sc = hm * 100.0 / m10_height(m)
    gate = row.get("gate", "")
    if gate not in GATES10: raise RuntimeError(f"977 meadows: {path}'s gate {gate!r} is not one of {GATES10}")
    group = bool(row.get("group", 0))
    F = unreal.RDWildFoliage()
    F.set_editor_property("mesh", m); F.set_editor_property("kind", kind)
    F.set_editor_property("density", 0.0 if group else float(dens) * float(DENS.get(kind, 1.0)))
    lo, hi = SCALE.get(kind, [0.8, 1.2])
    if group: lo, hi = 0.9, 1.1          # (a group's member: its design gives the size, the entry a little spread)
    F.set_editor_property("scale_min", sc * lo); F.set_editor_property("scale_max", sc * hi)
    s = 30.0
    if "s" in flags:
        i = flags.index("s"); s = float("".join(ch for ch in flags[i + 1:] if ch.isdigit()) or 30)
    elif kind in ("grass", "flower", "reed", "crop"): s = 38.0
    elif kind == "tree": s = 32.0
    elif kind in ("rock", "ice"): s = 55.0
    F.set_editor_property("slope_max", s)
    sink_cm = {"tree": 20.0, "rock": hm * 100 * 0.2, "ice": hm * 100 * 0.25, "log": 8.0}.get(kind, 3.0)
    F.set_editor_property("sink", sink_cm / sc)
    F.set_editor_property("cull_distance", float(CULL10.get(kind, 30000) if not (kind == "rock" and hm < 1.5) else 20000))
    F.set_editor_property("collision", "c" in flags); F.set_editor_property("align", "a" in flags)
    F.set_editor_property("near_only", "n" in flags); F.set_editor_property("clump", 0.8 if "k" in flags else 0.0)
    F.set_editor_property("near_water", -1.0 if "W" in flags else (1.0 if "w" in flags else 0.0))
    F.set_editor_property("gate28", gate); F.set_editor_property("gate_only28", True)
    return F


def m10_designs(gk):
    """a group's designs drawn offline, seeded by its name: each role's members (their slots, count, scale) at a least distance from each
    other within the design's radius (an inner role within its share of it, an outer one beyond the rest), the members min..max kept;
    "<slot>,<dx>,<dy>,<scale>,<yaw>;..." (m, degrees)"""
    d = gk["design"]; nsl = len(gk["meshes"])
    rng = random.Random(zlib.crc32(gk["name"].encode("utf-8")) ^ 0x28A10)
    R = float(d.get("radius_m", 0.0)); least = float(d.get("least_m", 0.0)); lo, hi = d.get("members", [1, 1])
    out = []
    for k in range(int(d.get("n", 1))):
        mem = []
        for _attempt in range(40):
            mem = []
            for role in d["roles"]:
                each = role["slots"] == "each"
                slots = [k % nsl] if each else list(role["slots"])
                cnt = rng.randint(*role["count"])
                r0, r1 = 0.0, R
                if "inner" in role: r1 = R * float(role["inner"])
                if "outer" in role: r0 = R * (1.0 - float(role["outer"]))
                for _ in range(cnt):
                    for _try in range(60):
                        if R <= 0.0: x = y = 0.0
                        else:
                            a = rng.uniform(0.0, 2.0 * math.pi); rr = math.sqrt(rng.uniform((r0 / R) ** 2, (r1 / R) ** 2)) * R
                            x, y = rr * math.cos(a), rr * math.sin(a)
                        if all(math.hypot(x - m_[1], y - m_[2]) >= least for m_ in mem):
                            mem.append((rng.choice(slots), x, y, rng.uniform(*role["scale"]), rng.uniform(0.0, 360.0))); break
            if lo <= len(mem) <= hi: break
        if not (lo <= len(mem) <= hi): raise RuntimeError(f"977 meadows: group {gk['name']}'s design {k} has {len(mem)} members, not {lo}..{hi}")
        out.append(";".join(f"{sl},{x:.2f},{y:.2f},{sc:.3f},{yw:.1f}" for sl, x, y, sc, yw in mem))
    return out


def meadows():
    g = generator()
    J = json.load(open(MEADOWS_JSON, encoding="utf-8"))
    L7 = json.load(open(BIOMES_JSON, encoding="utf-8")).get("list7", {})
    # (every mesh named, checked before anything is written)
    paths = [r[0] for bn, rows in J["entries"].items() if not bn.startswith("_") for r in rows]
    paths += [p_ for gk in J["groups"] for p_ in gk["meshes"]]
    missing = sorted({p_ for p_ in paths if not m10_mesh(p_)})
    if missing: raise RuntimeError(f"977 meadows: meshes missing: {missing}")
    bios = list(g.get_editor_property("wild_biomes"))
    names = [B.get_editor_property("name") for B in bios]
    for bn in J["entries"]:
        if not bn.startswith("_") and bn not in names: raise RuntimeError(f"977 meadows: no biome {bn!r} on the generator")
    took = 0; added = {}
    for bi, B in enumerate(bios):
        bn = B.get_editor_property("name")
        fol = list(B.get_editor_property("foliage"))
        # (an appended entry stands after every other: one made between them since would move the others' occurrences when taken off)
        first = next((i for i, F in enumerate(fol) if F.get_editor_property("gate_only28")), len(fol))
        if any(not F.get_editor_property("gate_only28") for F in fol[first:]):
            REPORT.append(f"meadows: {bn}: an entry made after 977 meadows' last run stood behind its entries (run 977 meadows after the stages that append)")
        kept = [F for F in fol if not F.get_editor_property("gate_only28")]
        took += len(fol) - len(kept)
        for r in J["entries"].get(bn, []):
            path, kind, dens, hm, flags = r[:5]
            kept.append(m10_entry(path, kind, dens, hm, flags, r[5] if len(r) > 5 else {}, L7))
            added[bn] = added.get(bn, 0) + 1
        B.set_editor_property("foliage", kept); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    # (the groups: their designs drawn offline; each group's every mesh an appended entry of each of its biomes)
    groups = []
    rec = {"_doc": "Written by 977 meadows (PR 10) from meadows28.json's groups: each group's designs as the generator's WildGroups28 holds them, '<slot>,<dx m>,<dy m>,<scale>,<yaw>' a member, the slot an index into its meshes.", "groups": {}}
    for gk in J["groups"]:
        if gk.get("gate") not in GATES10: raise RuntimeError(f"977 meadows: group {gk['name']}'s gate {gk.get('gate')!r}")
        for bn in gk["biomes"]:
            if bn not in names: raise RuntimeError(f"977 meadows: group {gk['name']}'s biome {bn!r} is not on the generator")
            have = {F.get_editor_property("mesh").get_path_name().split(".")[0] for F in bios[names.index(bn)].get_editor_property("foliage")
                    if F.get_editor_property("gate_only28") and F.get_editor_property("mesh")}
            lost = [p_ for p_ in gk["meshes"] if p_.split(".")[0] not in have]
            if lost: raise RuntimeError(f"977 meadows: group {gk['name']}'s meshes {lost} are no appended entry of {bn}")
        ds = m10_designs(gk)
        nz = gk.get("noise", {}); sl = gk.get("slope", [0, 30])
        Gp = unreal.RDWildGroup28()
        for k_, v_ in (("name", gk["name"]), ("gate", gk["gate"]), ("biomes", list(gk["biomes"])), ("meshes", [m10_mesh(p_) for p_ in gk["meshes"]]), ("designs", ds),
                       ("cell_m", float(gk["cell_m"])), ("chance", float(gk["chance"])), ("min_weight", float(gk.get("min_weight", 0.7))),
                       ("noise_scale_m", float(nz.get("scale_m", 0.0))), ("noise_threshold", float(nz.get("threshold", 0.0))), ("noise_contrast", float(nz.get("contrast", 2.0))),
                       ("slope_min_deg", float(sl[0])), ("slope_max_deg", float(sl[1])), ("water_m", float(gk.get("water_m", 0.0))), ("water_mul", float(gk.get("water_mul", 1.0))),
                       ("landmark_m", float(gk.get("landmark_m", 0.0))), ("landmark_mul", float(gk.get("landmark_mul", 1.0))), ("path_m", float(gk.get("path_m", 4.0)))):
            Gp.set_editor_property(k_, v_)
        groups.append(Gp)
        rec["groups"][gk["name"]] = {"meshes": gk["meshes"], "designs": ds, "members": [len(d_.split(";")) for d_ in ds]}
    g.set_editor_property("wild_groups28", groups)
    with open(DESIGNS_JSON, "w", encoding="utf-8", newline="\n") as f_:
        json.dump(rec, f_, indent=1); f_.write("\n")
    # (the rules: layers28.json's and its switches'; every gated key must name an entry now)
    L28 = wild_layers28.load()
    n = wild_layers28.apply(g, L28["rules"], REPORT, strict=True, gated=L28.get("gated28"), optional=L28.get("_optional", []))
    gmiss = []
    for gate, gr in L28.get("gated28", {}).items():
        if gate.startswith("_"): continue
        for key in gr:
            if key.startswith("_"): continue
            bs, mesh = wild_layers28.split_key(key)
            if not any(B.get_editor_property("name").lower() in bs and wild_layers28._mesh_is(F.get_editor_property("mesh"), mesh)
                       for B in g.get_editor_property("wild_biomes") for F in B.get_editor_property("foliage")):
                gmiss.append(f"{gate}:{key}")
    if gmiss: raise RuntimeError(f"977 meadows: gated keys naming no entry: {gmiss}")
    g.modify(); les.save_current_level()
    # (read back from the level as saved)
    bk = {}; n_app = 0
    for B in g.get_editor_property("wild_biomes"):
        a = sum(1 for F in B.get_editor_property("foliage") if F.get_editor_property("gate_only28"))
        q = sum(1 for F in B.get_editor_property("foliage") if str(F.get_editor_property("gate28")))
        n_app += a
        if a or q: bk[B.get_editor_property("name")] = f"{a} appended, {q} with a switch"
    got = len(g.get_editor_property("wild_groups28"))
    if got != len(groups): raise RuntimeError(f"977 meadows: {len(groups)} groups set, {got} read back")
    if n_app != sum(added.values()): raise RuntimeError(f"977 meadows: {added} appended, {n_app} read back")
    gd = ", ".join(f"{k}: {len(v['designs'])} designs of {min(v['members'])}-{max(v['members'])}" for k, v in rec["groups"].items())
    REPORT.append(f"meadows: {took} earlier entries taken off, {added} appended; {got} groups ({gd}); {n} entries ruled; by biome {bk}")


# ================================================================================================ PR 9: the farms
FARMS_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "farms28.json")
FARMYARD_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "farmyard28.json")
EDGE_CULL = {"grass": 6000.0, "flower": 5000.0}          # (887's CULL for the kinds; a tall grass 7000)


def load_farms28():
    with open(FARMS_JSON, encoding="utf-8") as f:
        return json.load(f)


def farms_biome(g):
    bios = list(g.get_editor_property("wild_biomes"))
    for bi, B in enumerate(bios):
        if str(B.get_editor_property("name")) == "farms": return bios, bi
    raise RuntimeError("977 farms: no farms biome on the generator (run 887 data)")


def mesh_height28(m):
    bb = m.get_bounding_box()
    return max(1.0, bb.max.z - bb.min.z)


def farms():
    """the crops' layouts, the numbers and the edges' plants (see the head)"""
    g = generator()
    J = load_farms28()
    bios, bi = farms_biome(g)
    B = bios[bi]
    crop_names = [str(c.get_editor_property("name")) for c in B.get_editor_property("crops")]
    lines = []
    for c in J["crops"]:
        if c["crop"] not in crop_names: raise RuntimeError(f"977 farms: {c['crop']!r} is no crop of the farms biome ({crop_names})")
        if c["layout"] not in ("rows", "broadcast", "patches"): raise RuntimeError(f"977 farms: {c['crop']}'s layout {c['layout']!r}")
        lines.append(f"{c['crop']}|{c['layout']}|{float(c.get('density', 1.0)):.3f}")
    params = [f"{k}={float(v):g}" for k, v in J["params"].items()]
    # (the edges' plants: every mesh checked first; the entries of a run before (no density, no crop, a mesh of the json or of the last
    # run's list) taken out, their materials kept by mesh (977 wind's sway), the new ones appended)
    missing = [e["path"] for e in J["edge"] if not (lambda m: m and isinstance(m, unreal.StaticMesh))(unreal.load_asset(e["path"]))]
    if missing: raise RuntimeError("977 farms: missing edge meshes " + "; ".join(missing))
    old_paths = {e["path"] for e in J["edge"]} | {str(x).split("|")[0] for x in g.get_editor_property("wild_farm_edge28")}
    fol = list(B.get_editor_property("foliage"))
    kept_mats, keep = {}, []
    for F in fol:
        m = F.get_editor_property("mesh")
        if m and F.get_editor_property("density") <= 0 and F.get_editor_property("crop") < 0 and pkg(m) in old_paths:
            kept_mats[pkg(m)] = list(F.get_editor_property("materials")); continue
        keep.append(F)
    removed = len(fol) - len(keep)
    edge_lines, took = [], []
    for e in J["edge"]:
        m = unreal.load_asset(e["path"])
        h = mesh_height28(m)
        # (scaled to its height, but never wider than a plant of its role: the meadows' 5 cm ground flowers scaled to 45 cm lay as flat
        # discs 50 cm across in f28e's pictures, read as puddles; they were taken out, and the width keeps any other from it)
        bb = m.get_bounding_box(); wd = max(bb.max.x - bb.min.x, bb.max.y - bb.min.y, 1.0)
        wcap = float(e.get("width_m", 0.35 if e["role"] == "flower" else 1.2)) * 100.0
        sc = min(float(e["height_m"]) * 100.0 / h, wcap / wd)
        F = unreal.RDWildFoliage()
        F.set_editor_property("mesh", m); F.set_editor_property("kind", e["kind"]); F.set_editor_property("density", 0.0)
        F.set_editor_property("scale_min", sc * 0.8); F.set_editor_property("scale_max", sc * 1.2)
        F.set_editor_property("slope_max", 35.0); F.set_editor_property("sink", 3.0 / sc)
        F.set_editor_property("cull_distance", 7000.0 if e["role"] == "tall" else EDGE_CULL.get(e["kind"], 6000.0))
        F.set_editor_property("collision", False); F.set_editor_property("align", False); F.set_editor_property("near_only", True)
        F.set_editor_property("clump", 0.0); F.set_editor_property("near_water", 0.0); F.set_editor_property("crop", -1)
        if e["path"] in kept_mats: F.set_editor_property("materials", kept_mats[e["path"]])
        keep.append(F)
        edge_lines.append(f"{e['path']}|{float(e['weight']):g}|{e['role']}")
        took.append(f"{e['path'].rsplit('/', 1)[-1]} ({e['role']}, {h:.0f} cm high {wd:.0f} cm wide -> x{sc:.2f}: {h * sc / 100.0:.2f} m, {wd * sc / 100.0:.2f} m wide)")
    B.set_editor_property("foliage", keep); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    g.set_editor_property("wild_farm_crops28", lines)
    g.set_editor_property("wild_farm_params28", params)
    g.set_editor_property("wild_farm_edge28", edge_lines)
    g.modify(); les.save_current_level()
    # (read back from the level as saved)
    bios2, bi2 = farms_biome(g)
    n_edge = sum(1 for F in bios2[bi2].get_editor_property("foliage")
                 if F.get_editor_property("density") <= 0 and F.get_editor_property("crop") < 0 and F.get_editor_property("mesh") and pkg(F.get_editor_property("mesh")) in {e["path"] for e in J["edge"]})
    REPORT.append(f"farms: {len(lines)} crops' layouts ({', '.join(l.split('|')[0] + ' ' + l.split('|')[1] for l in lines)}), {len(params)} numbers, "
                  f"{n_edge} edge entries in the farms biome ({removed} of a run before taken out, {len(kept_mats)} kept their materials): " + "; ".join(took))


# (UE's FRotator as a matrix: the rows are the turned X, Y and Z axes (FRotationMatrix))
def rot_rows(pitch, yaw, roll):
    p, y, r = math.radians(pitch), math.radians(yaw), math.radians(roll)
    SP, CP, SY, CY, SR, CR = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    return ((CP * CY, CP * SY, SP), (SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP), (-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP))


def turn(v, M):
    return tuple(v[0] * M[0][i] + v[1] * M[1][i] + v[2] * M[2][i] for i in range(3))


def box_after(mn, mx, sc, pitch, yaw, roll):
    """the mesh's box corners scaled, then turned: their box (cm)"""
    M = rot_rows(pitch, yaw, roll)
    cs = [turn(((mx[0] if k & 1 else mn[0]) * sc[0], (mx[1] if k & 2 else mn[1]) * sc[1], (mx[2] if k & 4 else mn[2]) * sc[2]), M) for k in range(8)]
    return [min(c[i] for c in cs) for i in range(3)], [max(c[i] for c in cs) for i in range(3)]


def obb_corners(o):
    a = math.radians(o["yaw_extra"]); ca, sa = math.cos(a), math.sin(a)
    return [(o["cx"] + ca * dx - sa * dy, o["cy"] + sa * dx + ca * dy) for dx, dy in ((o["hx"], o["hy"]), (-o["hx"], o["hy"]), (-o["hx"], -o["hy"]), (o["hx"], -o["hy"]))]


def obb_apart(a, b, gap):
    """two footprints (turned rectangles, m) at least gap apart along some axis (the separating axes of both)"""
    ca, cb = obb_corners(a), obb_corners(b)
    for o in (a, b):
        t = math.radians(o["yaw_extra"])
        for ax in ((math.cos(t), math.sin(t)), (-math.sin(t), math.cos(t))):
            pa = [p[0] * ax[0] + p[1] * ax[1] for p in ca]; pb = [p[0] * ax[0] + p[1] * ax[1] for p in cb]
            if max(pa) + gap <= min(pb) or max(pb) + gap <= min(pa): return True
    return False


def farmyard():
    """the farmyard groups' designs made by farms28.json's rules (see the head)"""
    g = generator()
    J = load_farms28()
    meshes, mesh_ix, kinds, missing, took = [], {}, {}, [], []
    for kind, K in J["pieces"].items():
        lst = []
        for c in K["meshes"]:
            m = unreal.load_asset(c["path"])
            if not m or not isinstance(m, unreal.StaticMesh): missing.append(f"{kind}: {c['path']}"); continue
            bb = m.get_bounding_box()
            mn, mx = (bb.min.x, bb.min.y, bb.min.z), (bb.max.x, bb.max.y, bb.max.z)
            if c["path"] not in mesh_ix: mesh_ix[c["path"]] = len(meshes); meshes.append(m)
            lst.append({"path": c["path"], "ix": mesh_ix[c["path"]], "min": mn, "max": mx})
            took.append(f"{kind}: {c['path'].rsplit('/', 1)[-1]} {mx[0] - mn[0]:.0f}x{mx[1] - mn[1]:.0f}x{mx[2] - mn[2]:.0f} cm")
        kinds[kind] = lst
    if missing: raise RuntimeError("977 farmyard: missing " + "; ".join(missing))

    def piece(kind, rng):
        K = J["pieces"][kind]; c = rng.choice(kinds[kind])
        mn, mx = c["min"], c["max"]
        ext = [mx[i] - mn[i] for i in range(3)]
        pitch = roll = 0.0
        if K.get("lie") and ext[2] >= max(ext[0], ext[1]): pitch = 90.0          # (its longest side up: laid along X)
        if K.get("flat"):
            thin = ext.index(min(ext))
            if thin == 0: pitch = 90.0
            elif thin == 1: roll = 90.0
        a, b = box_after(mn, mx, (1, 1, 1), pitch, 0.0, roll)
        e = [b[i] - a[i] for i in range(3)]
        base_yaw = 90.0 if e[1] > e[0] and K["measure"] != "box" else 0.0          # (its long side along X)
        f = rng.uniform(*K["size_m"])
        if K["measure"] == "box":
            bm = K["box_m"]; sc = tuple(bm[i] * 100.0 * f / max(1.0, ext[i]) for i in range(3))
        else:
            s = f * 100.0 / max(1.0, max(e[0], e[1]) if K["measure"] == "length" else e[2]); sc = (s, s, s)
        a, b = box_after(mn, mx, sc, pitch, base_yaw, roll)
        return {"kind": kind, "ix": c["ix"], "pitch": pitch, "roll": roll, "base_yaw": base_yaw, "sc": sc, "collide": bool(K.get("collide")),
                "ox": (a[0] + b[0]) / 200.0, "oy": (a[1] + b[1]) / 200.0, "hx": (b[0] - a[0]) / 200.0, "hy": (b[1] - a[1]) / 200.0, "yaw_extra": 0.0}

    def at(o, px, py):
        """its pivot at (px, py): its footprint's middle"""
        t = math.radians(o["yaw_extra"])
        o["px"], o["py"] = px, py
        o["cx"], o["cy"] = px + math.cos(t) * o["ox"] - math.sin(t) * o["oy"], py + math.sin(t) * o["ox"] + math.cos(t) * o["oy"]

    designs, lines = [], []
    for spec in J["designs"]:
        rng = random.Random(zlib.crc32(spec["name"].encode("utf-8")))
        parts = []
        A = piece(spec["anchor"], rng)
        A["yaw_extra"] = 0.0 if spec["use"] in ("trough", "manure") else rng.uniform(-12.0, 12.0)
        at(A, 0.0, 0.0); parts.append(A)
        d0 = rng.uniform(0.0, 360.0)
        for kind, lo, hi in spec["items"]:
            K = J["pieces"][kind]
            for _ in range(rng.randint(lo, hi)):
                o = piece(kind, rng)
                ok = False
                for attempt in range(80):
                    h = parts[0] if attempt < 30 else rng.choice(parts)
                    ang = math.radians(d0 + rng.gauss(0.0, max(5.0, float(spec.get("spread", 60)))))
                    gap = rng.uniform(*K["gap"])
                    o["yaw_extra"] = (h["yaw_extra"] + rng.uniform(-15.0, 15.0) + rng.choice((0.0, 0.0, 90.0))) if K["yaw"] == "align" else rng.uniform(0.0, 360.0)
                    # (walked out from its host along the way until it meets nothing nearer than its gap)
                    d = 0.0
                    while d < 8.0:
                        cx, cy = h["cx"] + math.cos(ang) * d, h["cy"] + math.sin(ang) * d
                        t = math.radians(o["yaw_extra"])
                        at(o, cx - (math.cos(t) * o["ox"] - math.sin(t) * o["oy"]), cy - (math.sin(t) * o["ox"] + math.cos(t) * o["oy"]))
                        if all(obb_apart(o, q, gap) for q in parts): ok = True; break
                        d += 0.05
                    if ok: break
                if ok: parts.append(o)
        # (the group's middle at the middle of its footprints' box; its radius to the farthest corner)
        cs = [c for q in parts for c in obb_corners(q)]
        mx_, my_ = (min(c[0] for c in cs) + max(c[0] for c in cs)) / 2.0, (min(c[1] for c in cs) + max(c[1] for c in cs)) / 2.0
        for q in parts: at(q, q["px"] - mx_, q["py"] - my_)
        rad = max(math.hypot(c[0] - mx_, c[1] - my_) for c in cs)
        segs = [f"{q['ix']},{q['px']:.3f},{q['py']:.3f},{q['base_yaw'] + q['yaw_extra']:.1f},{q['pitch']:.1f},{q['roll']:.1f},"
                f"{q['sc'][0]:.4f},{q['sc'][1]:.4f},{q['sc'][2]:.4f},{1 if q['collide'] else 0}" for q in parts]
        lines.append(f"{spec['name']}|{spec['use']}|{rad:.2f}|" + ";".join(segs))
        designs.append({"name": spec["name"], "use": spec["use"], "radius_m": round(rad, 2), "kinds": [q["kind"] for q in parts], "line": lines[-1]})
    uses = {u: sum(1 for d in designs if d["use"] == u) for u in ("yard", "gate", "trough", "manure")}
    if uses["yard"] + uses["gate"] != 24: REPORT.append(f"farmyard: WARNING {uses['yard'] + uses['gate']} yard and gate designs, not 24")
    out = {"_about": "Written by 977_improvements28.py farmyard from farms28.json's pieces and designs (the list of 2026-12-14, PR 9): each design's line "
                     "as the generator's WildFarmyard28 holds it, <name>|<use>|<radius m>|<mesh>,<x m>,<y m>,<yaw>,<pitch>,<roll>,<sx>,<sy>,<sz>,<collide>;... "
                     "(mesh: an index into meshes). Made, not hand formatted: run the stage again to change it.",
           "meshes": [pkg(m) for m in meshes], "designs": designs}
    with open(FARMYARD_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump(out, f, indent=1)
        f.write("\n")
    g.set_editor_property("wild_farm_meshes28", meshes)
    g.set_editor_property("wild_farmyard28", lines)
    g.modify(); les.save_current_level()
    REPORT.append(f"farmyard: {len(designs)} designs {uses}, {len(meshes)} meshes: " + "; ".join(took)
                  + " | designs: " + "; ".join(f"{d['name']} r{d['radius_m']} {'+'.join(d['kinds'])}" for d in designs))


# ================================================================================================ PR 12: the savannahs
SAV_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "savannah28.json")
BIOMES_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "biomes.json")
# (887's: the cull by kind (a rock under 1.5 m 200 m) and the steepest ground by kind)
SAV_CULL = {"tree": 110000, "ice": 110000, "rock": 60000, "bush": 25000, "log": 20000, "grass": 6000, "flower": 5000, "reed": 9000, "crop": 7000}


def sav_entry(e, scale_by_kind):
    """an entry of savannah28.json as 887 data makes biomes.json's (its density as given: list 7's multipliers not applied)"""
    m = unreal.load_asset(e["mesh"])
    kind, hm, flags = e["kind"], float(e["height_m"]), e.get("flags", "")
    bb = m.get_bounding_box(); sc = hm * 100.0 / max(1.0, bb.max.z - bb.min.z)
    F = unreal.RDWildFoliage()
    F.set_editor_property("mesh", m); F.set_editor_property("kind", kind); F.set_editor_property("density", float(e["density"]))
    lo, hi = scale_by_kind.get(kind, [0.8, 1.2])
    F.set_editor_property("scale_min", sc * lo); F.set_editor_property("scale_max", sc * hi)
    s = 30.0
    if "s" in flags:
        i = flags.index("s"); s = float("".join(ch for ch in flags[i + 1:] if ch.isdigit()) or 30)
    elif kind in ("grass", "flower", "reed", "crop"): s = 38.0
    elif kind == "tree": s = 32.0
    elif kind in ("rock", "ice"): s = 55.0
    F.set_editor_property("slope_max", s)
    sink_cm = {"tree": 20.0, "rock": hm * 100 * 0.2, "ice": hm * 100 * 0.25, "log": 8.0}.get(kind, 3.0)
    F.set_editor_property("sink", sink_cm / sc)
    F.set_editor_property("cull_distance", float(SAV_CULL.get(kind, 30000) if not (kind == "rock" and hm < 1.5) else 20000))
    F.set_editor_property("collision", "c" in flags); F.set_editor_property("align", "a" in flags)
    F.set_editor_property("near_only", "n" in flags); F.set_editor_property("clump", 0.8 if "k" in flags else 0.0)
    F.set_editor_property("savannah_only28", True)
    return F


def savannah():
    cfg = json.load(open(SAV_JSON, encoding="utf-8"))
    scale_by_kind = json.load(open(BIOMES_JSON, encoding="utf-8")).get("list7", {}).get("scale", {})
    # (every mesh by its path, before anything changes)
    missing = [e["mesh"] for e in cfg["entries"] if not isinstance(unreal.load_asset(e["mesh"]), unreal.StaticMesh)]
    if missing: raise RuntimeError(f"977 savannah: meshes not found: {missing}")
    g = generator()
    bios = list(g.get_editor_property("wild_biomes"))
    names = [str(B.get_editor_property("name")).lower() for B in bios]
    if cfg["biome"].lower() not in names: raise RuntimeError(f"977 savannah: no biome {cfg['biome']!r} in the generator's table")
    keys = [(k, wild_layers28.split_key(k), r) for k, r in cfg["rules"].items() if not k.startswith("_")]
    hits = {k: 0 for k, _, _ in keys}
    n_old = n_moved = n_rule = 0
    for bi, B in enumerate(bios):
        bn = names[bi]
        fol = list(B.get_editor_property("foliage"))
        # (an earlier run's entries out, their swaying materials kept by mesh; a savannah-only entry followed by another entry is
        # counted: put last again here, the other entries' salts are the table's before PR 12)
        olds = [F for F in fol if F.get_editor_property("savannah_only28")]
        last_other = max([i for i, F in enumerate(fol) if not F.get_editor_property("savannah_only28")], default=-1)
        n_moved += sum(1 for i, F in enumerate(fol) if F.get_editor_property("savannah_only28") and i < last_other)
        kept_mats = {pkg(F.get_editor_property("mesh")): list(F.get_editor_property("materials")) for F in olds if F.get_editor_property("mesh")}
        n_old += len(olds)
        fol = [F for F in fol if not F.get_editor_property("savannah_only28")]
        if bn == cfg["biome"].lower():
            for e in cfg["entries"]:
                F = sav_entry(e, scale_by_kind)
                mats = kept_mats.get(pkg(F.get_editor_property("mesh")))
                if mats: F.set_editor_property("materials", mats)
                fol.append(F)
        for fi, F in enumerate(fol):
            L = None
            for k, (bs, mesh), r in keys:
                if bn in bs and wild_layers28._mesh_is(F.get_editor_property("mesh"), mesh):
                    L = wild_layers28.make_layer(r, L if L is not None else unreal.RDWildLayer28()); hits[k] += 1
            F.set_editor_property("savannah_rule28", L is not None)
            F.set_editor_property("savannah_layer28", L if L is not None else unreal.RDWildLayer28())
            if L is not None: n_rule += 1
            fol[fi] = F
        B.set_editor_property("foliage", fol)
        bios[bi] = B
    unmatched = [k for k, n in hits.items() if n == 0]
    if unmatched: raise RuntimeError(f"977 savannah: keys naming no entry: {unmatched}")
    g.set_editor_property("wild_biomes", bios)
    g.modify(); les.save_current_level()
    # (read back from the generator: copies written nowhere would read 0)
    only = rule = 0; order_ok = True; laid = []
    for B in g.get_editor_property("wild_biomes"):
        seen_only = False
        for F in B.get_editor_property("foliage"):
            if F.get_editor_property("savannah_only28"):
                only += 1; seen_only = True; laid.append(F.get_editor_property("mesh").get_name())
            elif seen_only: order_ok = False
            if F.get_editor_property("savannah_rule28") and wild_layers28.layer_any(F.get_editor_property("savannah_layer28")): rule += 1
    if only != len(cfg["entries"]) or rule != n_rule or not order_ok:
        raise RuntimeError(f"977 savannah: read back {only} savannah-only entries (want {len(cfg['entries'])}), {rule} rules (want {n_rule}), last {order_ok}")
    REPORT.append(f"savannah: {only} entries appended to {cfg['biome']} ({', '.join(laid)}; {n_old} of an earlier run taken out, {n_moved} of them were not last),"
                  f" {rule} entries with a savannah rule; run 977 wind, 927 collide fix, 944 nanite_wild and 869 after it")


# ================================================================================================ PR 13: the jungle dressed
JUNGLE_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "jungle28.json")
BIOMES_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "biomes.json")
J28_CULL = {"tree": 110000, "ice": 110000, "rock": 60000, "bush": 25000, "log": 20000, "grass": 6000, "flower": 5000, "reed": 9000, "crop": 7000}   # (887's)
J28_MAC = "/Engine/EngineMaterials/T_Default_MacroVariation"
# (the moss and the wet foot: N the vertex normal (world), H the height over the pivot (cm), Mac the macro variation's noise; the
# numbers baked in from jungle28.json's "moss"; Moss, Wet and WetH the function's parameters J28Moss, J28Wet, J28WetH)
J28_MOSS_C = """float up = smoothstep(UPS, UPE, N.z);
float m = saturate(up * Moss * saturate(Mac * 1.6 - 0.2));
float w = saturate(Wet) * (1.0 - smoothstep(0.0, max(WetH, 1.0), H));
float3 c = lerp(BC.rgb, MC.rgb * (0.7 + 0.6 * Mac), m);
return c * lerp(1.0, DARK, w);"""
J28_MOSS_R = """float up = smoothstep(UPS, UPE, N.z);
float m = saturate(up * Moss * saturate(Mac * 1.6 - 0.2));
float w = saturate(Wet) * (1.0 - smoothstep(0.0, max(WetH, 1.0), H));
float r = lerp(R, MOSSR, m);
return lerp(r, r * WETR, w);"""


def j28_data():
    return json.load(open(JUNGLE_JSON, encoding="utf-8"))


def j28_check(J):
    """every asset the json names, loaded (the stage stops on a missing one: its name says what to fix)"""
    miss = []
    def need(p_, cls):
        a = unreal.load_asset(p_) if EAL.does_asset_exist(p_) else None
        if not a or not isinstance(a, cls): miss.append(p_); return None
        return a
    for e in J["entries"]: need(e["path"], unreal.StaticMesh)
    for p_ in J["standins"]: need(p_, unreal.StaticMesh)
    for s_ in J["swarms"]: need(s_["system"], unreal.NiagaraSystem)
    need(J["shaft"]["mesh"], unreal.StaticMesh)
    need(J28_MAC, unreal.Texture)
    mist = next((p_ for p_ in J["mist"]["systems"] if EAL.does_asset_exist(p_) and isinstance(unreal.load_asset(p_), unreal.NiagaraSystem)), None)
    if not mist: miss.append(" or ".join(J["mist"]["systems"]))
    mat = next((p_ for p_ in J["shaft"]["materials"] if EAL.does_asset_exist(p_) and isinstance(unreal.load_asset(p_), unreal.MaterialInterface)), None)
    if not mat: miss.append(" or ".join(J["shaft"]["materials"]))
    if miss: raise RuntimeError("977 jungle: missing assets: " + "; ".join(miss))
    REPORT.append(f"jungle: {len(J['entries'])} entries, {len(J['standins'])} stand-ins, {len(J['swarms'])} swarms, the mist {mist}, "
                  f"the shaft {J['shaft']['mesh'].rsplit('/', 1)[-1]} in {mat.rsplit('/', 1)[-1]}: every asset found")
    return mist, mat


def j28_node(f, cls, x, y, **props):
    e = MEL.create_material_expression_in_function(f, cls, x, y)
    for k, v in props.items(): e.set_editor_property(k, v)
    return e


def j28_link(a, out, b, inp):
    assert MEL.connect_material_expressions(a, out, b, inp), ("connect", a.get_name(), out, b.get_name(), inp)


def j28_moss_function(J):
    """MF_RD_JungleMoss28: BaseColor and Roughness in and out, moss on the faces turned up and the foot wet (made once, its graph made
    again in place: the copies call it)"""
    M = J["moss"]; folder = J["folder"]; name = M["function"]; path = f"{folder}/{name}"
    if not EAL.does_directory_exist(folder): EAL.make_directory(folder)
    if EAL.does_asset_exist(path):
        f = unreal.load_asset(path); MEL.delete_all_material_expressions_in_function(f)
    else: f = at.create_asset(name, folder, unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())
    FI = unreal.FunctionInputType
    def fin(nm, kind, y, pv):
        i = j28_node(f, unreal.MaterialExpressionFunctionInput, -1600, y, input_name=nm, input_type=kind)
        i.set_editor_property("use_preview_value_as_default", True)
        i.set_editor_property("preview_value", unreal.Vector4f(pv, pv, pv, 1.0))
        return i
    bc = fin("BaseColor", FI.FUNCTION_INPUT_VECTOR3, -300, 0.5)
    ro = fin("Roughness", FI.FUNCTION_INPUT_SCALAR, 500, 0.5)
    nrm = j28_node(f, unreal.MaterialExpressionVertexNormalWS, -1600, -150)
    wp = j28_node(f, unreal.MaterialExpressionWorldPosition, -1600, 0)
    op = j28_node(f, unreal.MaterialExpressionObjectPositionWS, -1600, 100)
    sub = j28_node(f, unreal.MaterialExpressionSubtract, -1400, 50); j28_link(wp, "", sub, "A"); j28_link(op, "", sub, "B")
    hz = j28_node(f, unreal.MaterialExpressionComponentMask, -1250, 50, r=False, g=False, b=True, a=False); j28_link(sub, "", hz, "")
    wxy = j28_node(f, unreal.MaterialExpressionComponentMask, -1400, 200, r=True, g=True, b=False, a=False); j28_link(wp, "", wxy, "")
    uv = j28_node(f, unreal.MaterialExpressionDivide, -1250, 200, const_b=float(M["noise_cm"])); j28_link(wxy, "", uv, "A")
    tex = unreal.load_asset(J28_MAC)
    mac = j28_node(f, unreal.MaterialExpressionTextureSample, -1100, 200, texture=tex, sampler_type=sampler_type(tex))
    j28_link(uv, "", mac, "UVs")
    pm = j28_node(f, unreal.MaterialExpressionScalarParameter, -1100, 350, parameter_name="J28Moss", default_value=float(M["amount"]))
    pw = j28_node(f, unreal.MaterialExpressionScalarParameter, -1100, 420, parameter_name="J28Wet", default_value=float(M["wet"]))
    ph = j28_node(f, unreal.MaterialExpressionScalarParameter, -1100, 490, parameter_name="J28WetH", default_value=float(M["wet_height_cm"]))
    c = M["color"]
    pc = j28_node(f, unreal.MaterialExpressionVectorParameter, -1100, 560, parameter_name="J28MossColor", default_value=unreal.LinearColor(c[0], c[1], c[2], 1.0))
    for e_ in (pm, pw, ph, pc):
        try: e_.set_editor_property("group", "Jungle28")
        except Exception: pass
    def custom(code, ins, x, y, kind):
        cu = j28_node(f, unreal.MaterialExpressionCustom, x, y)
        cu.set_editor_property("code", code.replace("UPS", f"{float(M['up_start']):.4f}").replace("UPE", f"{float(M['up_end']):.4f}")
                               .replace("DARK", f"{float(M['wet_darken']):.4f}").replace("MOSSR", f"{float(M['moss_rough']):.4f}").replace("WETR", f"{float(M['wet_rough']):.4f}"))
        cu.set_editor_property("output_type", kind)
        cu.set_editor_property("description", "JungleMoss28")
        lst = []
        for nm, _src, _o in ins:
            ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); lst.append(ci)
        cu.set_editor_property("inputs", lst)
        for nm, src, o in ins: j28_link(src, o, cu, nm)
        return cu
    common = [("N", nrm, ""), ("H", hz, ""), ("Mac", mac, "R"), ("Moss", pm, ""), ("Wet", pw, ""), ("WetH", ph, "")]
    cc = custom(J28_MOSS_C, [("BC", bc, ""), ("MC", pc, "")] + common, -700, -200, unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cr = custom(J28_MOSS_R, [("R", ro, "")] + common, -700, 400, unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    o1 = j28_node(f, unreal.MaterialExpressionFunctionOutput, -300, -200, output_name="BaseColor"); j28_link(cc, "", o1, "")
    o2 = j28_node(f, unreal.MaterialExpressionFunctionOutput, -300, 400, output_name="Roughness"); j28_link(cr, "", o2, "")
    MEL.update_material_function(f, None)
    EAL.save_loaded_asset(f, False)
    REPORT.append(f"jungle: {name} made")
    return f


J28_MEMO = {}


def j28_copy(mi, mf, folder):
    """a material and its parents copied onto a copy of its base with MF_RD_JungleMoss28 between its base colour and roughness and their
    inputs; made once, never deleted (the level's entries point at them); (copy, how)"""
    key = mi.get_path_name()
    if key in J28_MEMO: return J28_MEMO[key]
    out = (None, "not a constant instance chain")
    if isinstance(mi, unreal.Material):
        dst = f"{folder}/M28J_{mi.get_name()[:48]}_{crc(mi.get_path_name())}"
        if EAL.does_asset_exist(dst): out = (unreal.load_asset(dst), "kept")
        elif mi.get_editor_property("use_material_attributes"): out = (None, "a material-attributes master: not mossed")
        elif not mi.get_path_name().startswith("/Game/"): out = (None, "not the project's")
        else:
            m = EAL.duplicate_asset(pkg(mi), dst)
            MP = unreal.MaterialProperty
            bcn = MEL.get_material_property_input_node(m, MP.MP_BASE_COLOR)
            if not bcn:
                out = (None, "no base colour input (a Substrate material?)")
                EAL.delete_asset(dst)
            else:
                bco = MEL.get_material_property_input_node_output_name(m, MP.MP_BASE_COLOR)
                call = MEL.create_material_expression(m, unreal.MaterialExpressionMaterialFunctionCall, -300, -200)
                call.set_material_function(mf)
                j28_link(bcn, bco, call, "BaseColor")
                rn = MEL.get_material_property_input_node(m, MP.MP_ROUGHNESS)
                if rn: j28_link(rn, MEL.get_material_property_input_node_output_name(m, MP.MP_ROUGHNESS), call, "Roughness")
                assert MEL.connect_material_property(call, "BaseColor", MP.MP_BASE_COLOR), ("base colour", dst)
                assert MEL.connect_material_property(call, "Roughness", MP.MP_ROUGHNESS), ("roughness", dst)
                m.set_editor_property("used_with_instanced_static_meshes", True)
                errs = MEL.recompile_material(m) or []
                EAL.save_loaded_asset(m, False)
                out = (m, "made" + (f" (errors {list(errs)[:2]})" if errs else ""))
    elif isinstance(mi, unreal.MaterialInstanceConstant):
        par = mi.get_editor_property("parent")
        pc, how = j28_copy(par, mf, folder) if par else (None, "no parent")
        if pc:
            dst = f"{folder}/{mi.get_name()[:48]}_J28_{crc(mi.get_path_name())}"
            c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else EAL.duplicate_asset(pkg(mi), dst)
            if c.get_editor_property("parent") != pc: MEL.set_material_instance_parent(c, pc)
            MEL.update_material_instance(c); EAL.save_loaded_asset(c, False)
            out = (c, how)
        else: out = (None, how)
    J28_MEMO[key] = out
    return out


def j28_entry(e, dens, scale, mats):
    """an entry as 887 data builds a biomes.json row ([path, kind, per_ha, height_m, flags]), marked the dressing's"""
    m = unreal.load_asset(e["path"]); kind = e["kind"]; hm = float(e["height_m"]); flags = e["flags"]
    bb = m.get_bounding_box(); sc = hm * 100.0 / max(1.0, bb.max.z - bb.min.z)
    F = unreal.RDWildFoliage()
    F.set_editor_property("mesh", m); F.set_editor_property("kind", kind)
    F.set_editor_property("density", float(e["per_ha"]) * float(dens.get(kind, 1.0)))
    lo, hi = scale.get(kind, [0.8, 1.2])
    F.set_editor_property("scale_min", sc * lo); F.set_editor_property("scale_max", sc * hi)
    s_ = 30.0
    if "s" in flags:
        i = flags.index("s"); s_ = float("".join(ch for ch in flags[i + 1:] if ch.isdigit()) or 30)
    elif kind in ("grass", "flower", "reed", "crop"): s_ = 38.0
    elif kind == "tree": s_ = 32.0
    elif kind in ("rock", "ice"): s_ = 55.0
    F.set_editor_property("slope_max", s_)
    F.set_editor_property("sink", {"tree": 20.0, "rock": hm * 100 * 0.2, "ice": hm * 100 * 0.25, "log": 8.0}.get(kind, 3.0) / sc)
    cull = float(J28_CULL.get(kind, 30000) if not (kind == "rock" and hm < 1.5) else 20000)
    if "cull_m" in e: cull = float(e["cull_m"]) * 100.0
    F.set_editor_property("cull_distance", cull)
    F.set_editor_property("collision", "c" in flags); F.set_editor_property("align", "a" in flags)
    F.set_editor_property("near_only", "n" in flags); F.set_editor_property("clump", 0.8 if "k" in flags else 0.0)
    F.set_editor_property("near_water", -1.0 if "W" in flags else (1.0 if "w" in flags else 0.0))
    if mats: F.set_editor_property("materials", mats)
    F.set_editor_property("jungle28", 1); F.set_editor_property("jungle_layer28", e["layer"])
    return F


def jungle():
    J = j28_data()
    mist, shaft_mat = j28_check(J)
    g = generator()
    B7 = json.load(open(BIOMES_JSON, encoding="utf-8"))
    L7 = B7.get("list7", {}); dens = L7.get("density", {}); scale = L7.get("scale", {})
    # (PR 4's jungles: every row a stand-in or one of its _tropical, which stay on both sides)
    jrow = next((b for b in B7["biomes"] if b["name"] == "jungles"), None)
    if not jrow: raise RuntimeError("977 jungle: biomes.json has no jungles (PR 4)")
    pr4 = [f_[0] for f_ in jrow.get("foliage", [])]; trop = set(jrow.get("_tropical", [])); stand = set(J["standins"])
    odd = [p_ for p_ in pr4 if p_ not in trop and p_ not in stand]
    if odd: REPORT.append(f"jungle: PR 4's rows neither stand-in nor tropical (kept on both sides): {odd}")
    clash = [e["path"] for e in J["entries"] if e["path"] in set(pr4)]
    if clash: raise RuntimeError(f"977 jungle: the dressing reuses PR 4's meshes (their rules would reach PR 4's entries): {clash}")
    # (the moss: the rocks', logs' and trunks' materials copied with MF_RD_JungleMoss28; a tree's leaves left as they are)
    mf = j28_moss_function(J)
    mats_of, how_all = {}, {}
    for e in J["entries"]:
        if not e.get("moss"): continue
        m = unreal.load_asset(e["path"]); out = []
        for s_ in mesh_slots(m):
            if not s_ or (e["kind"] == "tree" and leafy(s_)): out.append(None); continue
            c, how = j28_copy(s_, mf, J["folder"]); out.append(c)
            how_all[s_.get_path_name().rsplit("/", 1)[-1]] = how
        if any(out): mats_of[e["path"]] = out
    REPORT.append(f"jungle: moss on {len(mats_of)} meshes: " + ", ".join(f"{k} {v}" for k, v in sorted(how_all.items())))
    # (the jungles' list: the dressing made again and appended; the stand-ins marked; every other entry as it was)
    bios = list(g.get_editor_property("wild_biomes"))
    bi = next((i for i, B in enumerate(bios) if str(B.get_editor_property("name")) == "jungles"), None)
    if bi is None: raise RuntimeError("977 jungle: the generator has no jungles (887 data first)")
    B = bios[bi]
    fol = [F for F in B.get_editor_property("foliage") if F.get_editor_property("jungle28") != 1]
    n_stand, n_trop = 0, 0
    for i, F in enumerate(fol):
        m = F.get_editor_property("mesh"); mp = pkg(m) if m else ""
        side = 2 if mp in stand else 0
        n_stand += side == 2; n_trop += mp in trop
        F.set_editor_property("jungle28", side); fol[i] = F
    if n_stand != len(stand): REPORT.append(f"jungle: {n_stand} stand-in entries found of {len(stand)} listed")
    first = len(fol)
    for e in J["entries"]:
        fol.append(j28_entry(e, dens, scale, mats_of.get(e["path"], [])))
    B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    # (the rules: layers28.json's and the dressing's, the dressing's keys naming only its own entries)
    d = wild_layers28.load()
    wild_layers28.apply(g, d["rules"], REPORT, strict=True, gated=d.get("gated28"))          # (PR 10's gated rules kept: apply without them clears them)
    jkeys = list(d.get("_optional", []))
    for F in g.get_editor_property("wild_biomes")[bi].get_editor_property("foliage"):
        if F.get_editor_property("jungle28") != 1 and wild_layers28.layer_any(F.get_editor_property("layer28")):
            m = F.get_editor_property("mesh")
            if any(wild_layers28._mesh_is(m, wild_layers28.split_key(k)[1]) for k in jkeys):
                raise RuntimeError(f"977 jungle: a dressing rule reached {pkg(m)}, not the dressing's")
    # (the jungle's own swarms, its earlier rows taken out first)
    rows = [S for S in g.get_editor_property("wild_swarms") if S.get_editor_property("jungle28") != 1]
    for s_ in J["swarms"]:
        S = unreal.RDWildSwarm(); S.name = s_["name"]; S.system = unreal.load_asset(s_["system"]); S.biomes = ["jungles"]
        S.day = bool(s_["day"]); S.night = bool(s_["night"]); S.layer = int(s_["layer"]); S.height = float(s_["height"])
        S.scale = float(s_["scale"]); S.count = int(s_["count"]); S.coast = 2
        S.set_editor_property("jungle28", 1); rows.append(S)
    g.set_editor_property("wild_swarms", rows)
    # (the mist, the shafts and their numbers)
    g.set_editor_property("jungle_mist28", unreal.load_asset(mist))
    g.set_editor_property("jungle_shaft_mesh28", unreal.load_asset(J["shaft"]["mesh"]))
    g.set_editor_property("jungle_shaft_material28", unreal.load_asset(shaft_mat))
    g.set_editor_property("jungle_fx28", [f"{k}={v}" for k, v in J["effects"].items() if not k.startswith("_")])
    g.modify(); les.save_current_level()
    REPORT.append(f"jungle: {len(J['entries'])} entries appended at {first}, {n_stand} stand-ins, {n_trop} tropical kept; {len(J['swarms'])} swarms")
    # (read back from the level as saved)
    try: les.load_level(MAP)
    except Exception as e: REPORT.append(f"jungle: the level not loaded again ({e}): read from the open one")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    Bj = next(B_ for B_ in g.get_editor_property("wild_biomes") if str(B_.get_editor_property("name")) == "jungles")
    side = {0: 0, 1: 0, 2: 0}; lay = {}; ruled = 0; mossed = 0
    for F in Bj.get_editor_property("foliage"):
        j = F.get_editor_property("jungle28"); side[j] = side.get(j, 0) + 1
        if j == 1:
            ly = str(F.get_editor_property("jungle_layer28")); lay[ly] = lay.get(ly, 0) + 1
            ruled += bool(wild_layers28.layer_any(F.get_editor_property("layer28")))
            mossed += any(x and x.get_path_name().startswith(J["folder"] + "/") for x in F.get_editor_property("materials"))
    sw = sum(1 for S in g.get_editor_property("wild_swarms") if S.get_editor_property("jungle28") == 1)
    REPORT.append(f"jungle: read back: sides {side} (0 both, 1 the dressing, 2 the stand-ins), layers {lay}, {ruled} ruled, {mossed} mossed; "
                  f"{sw} jungle swarms; mist {g.get_editor_property('jungle_mist28')}, shaft {g.get_editor_property('jungle_shaft_mesh28')}, "
                  f"{len(g.get_editor_property('jungle_fx28'))} numbers")
    if side.get(1, 0) != len(J["entries"]) or sw != len(J["swarms"]) or not g.get_editor_property("jungle_mist28"):
        raise RuntimeError("977 jungle: the level read back other than written")


def jungle_sheet(out_dir):
    """each of the dressing's and the stand-ins' meshes pictured alone (a SceneCapture2D, as capture.py), 5 km over the level's origin,
    into out_dir as <layer>_<mesh>.png: the contact sheet the plan chooses by"""
    J = j28_data()
    os.makedirs(out_dir, exist_ok=True)
    world = ues.get_editor_world()
    rt = unreal.RenderingLibrary.create_render_target2d(world, 768, 768, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    made = []
    for e in J["entries"] + [{"layer": "standin", "path": p_} for p_ in J["standins"]]:
        m = unreal.load_asset(e["path"])
        if not m: REPORT.append(f"jungle_sheet: MISSING {e['path']}"); continue
        at0 = unreal.Vector(0.0, 0.0, 500000.0)
        a = eas.spawn_actor_from_class(unreal.StaticMeshActor, at0)
        cap = None
        try:
            a.static_mesh_component.set_static_mesh(m)
            b = m.get_bounds(); r = max(50.0, b.sphere_radius)
            c = unreal.Vector(at0.x + b.origin.x, at0.y + b.origin.y, at0.z + b.origin.z)
            d_ = r * 2.4
            cp = unreal.Vector(c.x - d_ * 0.7, c.y - d_ * 0.7, c.z + d_ * 0.35)
            cap = eas.spawn_actor_from_class(unreal.SceneCapture2D, cp, unreal.Rotator(roll=0, pitch=-15, yaw=45))
            comp = cap.capture_component2d
            comp.texture_target = rt
            comp.capture_source = unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR
            comp.fov_angle = 50.0
            comp.capture_every_frame = False; comp.capture_on_movement = False
            for _ in range(3): comp.capture_scene()
            fn = f"{e['layer']}_{m.get_name()}.png"
            unreal.RenderingLibrary.export_render_target(world, rt, out_dir, fn)
            made.append(fn)
        finally:
            if cap: eas.destroy_actor(cap)
            eas.destroy_actor(a)
    with open(os.path.join(out_dir, "index.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(made) + "\n")
    REPORT.append(f"jungle_sheet: {len(made)} pictures in {out_dir}")

# ================================================================================================ PR 14: the grass's colour from the ground
BLEND_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "blend28.json")
BLEND_BEFORE_JSON = os.path.join(REPO, "claude_ue5", "SourceArt", "wilderness", "blend28_before.json")
B28 = WILD + "/Blend28"
# (Base the base colour before it, Root the ground's colour at the root (custom data 1..3), S the blend's strength (custom data 4: 0 on a
# component without it, the material as before), P the vertex's local position (the mesh's own frame: z over the pivot), H the mesh's height
# (cm), Band the share of it the blend fades over, Gain the strength's scale: full at the foot, eased out to none at Band of the height)
BLEND_HLSL = r"""float3 b = (float3)Base;
float h = saturate(P.z / max(H, 1.0));
float w = 1.0 - smoothstep(0.0, max(Band, 0.01), h);
float s = saturate(S * Gain) * w;
return lerp(b, Root, s);"""
B28_PARAMS = (("B28HeightCm", "H", 100.0), ("B28Band", "Band", 0.35), ("B28Gain", "Gain", 1.0))
B28_BASES = {}
B28_COPIES = {}
B28_TOPS = {}
B28_STATS = {"bases_made": 0, "bases_kept": 0, "instances": 0, "errors": [], "feeds": {}}


def b28_load_before():
    if os.path.exists(BLEND_BEFORE_JSON):
        return json.load(open(BLEND_BEFORE_JSON, encoding="utf-8"))
    return {"_doc": "977 blend's record (the list of 2026-12-14, PR 14): each changed entry's materials before it ('<biome>|<index>|<mesh>': its Materials, '' an empty slot), for 977 blend_off", "entries": {}}


def b28_save_before(d):
    with open(BLEND_BEFORE_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump(d, f, indent=1, ensure_ascii=False, sort_keys=True); f.write("\n")


def b28_graph(m):
    """the blend in a copy of a base: a Custom node (its first input "Base", taken by URDBlend28::BlendBaseColor28 from what fed the base
    colour) on the instance's custom data and the local position; each node's desc 'rdb28'. What fed the base colour, as it was"""
    x0, y0 = -3200, 4400
    def n(cls, dx, dy, **pr):
        e = MEL.create_material_expression(m, cls, x0 + dx, y0 + dy)
        for k, v in pr.items(): e.set_editor_property(k, v)
        try: e.set_editor_property("desc", "rdb28")
        except Exception: pass
        return e
    feed = unreal.RDBlend28.base_color_feed28(m)
    lp = n(unreal.MaterialExpressionLocalPosition, 0, 0)
    root = n(unreal.MaterialExpressionPerInstanceCustomData3Vector, 0, 120, data_index=1)
    st = n(unreal.MaterialExpressionPerInstanceCustomData, 0, 240, data_index=4, const_default_value=0.0)
    cu = n(unreal.MaterialExpressionCustom, 600, 120)
    cu.set_editor_property("code", BLEND_HLSL)
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cu.set_editor_property("description", "Blend28")
    ins = []
    for nm in ["Base", "Root", "S", "P"] + [inp for _p, inp, _d in B28_PARAMS]:
        ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); ins.append(ci)
    cu.set_editor_property("inputs", ins)
    for src, nm in ((root, "Root"), (st, "S"), (lp, "P")):
        MEL.connect_material_expressions(src, "", cu, nm)
    for i, (pn, inp, dv) in enumerate(B28_PARAMS):
        sp = n(unreal.MaterialExpressionScalarParameter, 0, 360 + 120 * i, parameter_name=pn, default_value=dv)
        try: sp.set_editor_property("group", "Blend28")
        except Exception: pass
        MEL.connect_material_expressions(sp, "", cu, inp)
    if m.get_editor_property("use_material_attributes"):
        ga = n(unreal.MaterialExpressionGetMaterialAttributes, 900, -200)
        sa = n(unreal.MaterialExpressionSetMaterialAttributes, 1200, -200)
        ok = unreal.RDBlend28.blend_base_color28(m, cu, ga, sa)
    else:
        ok = unreal.RDBlend28.blend_base_color28(m, cu, None, None)
    if not ok:
        raise RuntimeError(f"977 blend: {m.get_name()}'s base colour ({feed!r}) not taken")
    return feed


def b28_base_copy(base):
    bp = base.get_path_name()
    if bp in B28_BASES: return B28_BASES[bp]
    dst = f"{B28}/M28B_{base.get_name()}_{crc(bp)}"
    c = None; made = False
    try:
        if EAL.does_asset_exist(dst):
            c = unreal.load_asset(dst); B28_STATS["bases_kept"] += 1
        else:
            if not bp.startswith("/Game/"): raise RuntimeError("not the project's")
            c = EAL.duplicate_asset(pkg(base), dst); made = True
            B28_STATS["feeds"][c.get_name()] = b28_graph(c)
            B28_STATS["bases_made"] += 1
        c.set_editor_property("used_with_instanced_static_meshes", True)
        errs = MEL.recompile_material(c) or []
        if errs: B28_STATS["errors"].append(f"{c.get_name()}: {list(errs)[:3]}")
        EAL.save_loaded_asset(c, only_if_is_dirty=False)
    except Exception as e:
        B28_STATS["errors"].append(f"{base.get_name()}: {e}")
        # (a copy whose blend failed half made is deleted: a rerun would find it and keep a base with no blend)
        if made and EAL.does_asset_exist(dst):
            try: EAL.delete_asset(dst)
            except Exception as e2: B28_STATS["errors"].append(f"{dst}: not deleted ({e2})")
        c = None
    B28_BASES[bp] = c
    return c


def b28_chain(mi, base_new):
    """a material instance's chain copied onto the blend's base (each parent instance too, so their values are kept); None if the chain is
    not of constant instances"""
    key = mi.get_path_name()
    if key in B28_COPIES: return B28_COPIES[key]
    if not isinstance(mi, unreal.MaterialInstanceConstant): return None
    par = mi.get_editor_property("parent")
    pc = base_new if (par is None or isinstance(par, unreal.Material)) else b28_chain(par, base_new)
    if pc is None: return None
    dst = f"{B28}/{mi.get_name()}_B28_{crc(key)}"
    c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else EAL.duplicate_asset(pkg(mi), dst)
    if not c: return None
    if c.get_editor_property("parent") != pc: MEL.set_material_instance_parent(c, pc)
    EAL.save_loaded_asset(c, only_if_is_dirty=False)
    B28_COPIES[key] = c; B28_STATS["instances"] += 1
    return c


def b28_top(src, base_new, hcm, cfg):
    """the slot's instance for a mesh height: an instance of ours over the source's copied chain (or over the base copy, for a bare
    material) with B28HeightCm, B28Band and B28Gain"""
    mid = b28_chain(src, base_new) if isinstance(src, unreal.MaterialInstance) else base_new
    if mid is None: return None
    key = (src.get_path_name(), hcm)
    if key in B28_TOPS: return B28_TOPS[key]
    nm = f"MI28B_{src.get_name()}_h{hcm}_{crc(src.get_path_name())}"
    dst = f"{B28}/{nm}"
    c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(nm, B28, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if not c: return None
    if c.get_editor_property("parent") != mid: MEL.set_material_instance_parent(c, mid)
    for pn, v in (("B28HeightCm", float(hcm)), ("B28Band", float(cfg["band"])), ("B28Gain", float(cfg["gain"]))):
        MEL.set_material_instance_scalar_parameter_value(c, pn, v)
    EAL.save_loaded_asset(c, only_if_is_dirty=False)
    B28_TOPS[key] = c; B28_STATS["instances"] += 1
    return c


def b28_wind_set(g):
    """977 wind's swaying set made again when it was made (a blend copy of a swaying material sways: its components take the offset's
    distance and the shadow rule); left empty when 977 wind never made it"""
    if len(g.get_editor_property("wild_wind_mats28")) == 0: return 0
    sw = swaying_set(g)
    g.set_editor_property("wild_wind_mats28", sw)
    return len(sw)


def blend():
    cfg = json.load(open(BLEND_JSON, encoding="utf-8"))
    if REBUILD:
        blend_off()
        if EAL.does_directory_exist(B28) and not EAL.delete_directory(B28):
            raise RuntimeError(f"977 blend rebuild: {B28} not deleted (an asset in use?): the old copies would stay")
        REPORT.append("blend: rebuild: the copies taken off and deleted")
    g = generator()
    before = b28_load_before()
    kinds = set(cfg["kinds"]); which = cfg.get("biomes", "all"); step = max(1, int(cfg.get("height_step_cm", 5)))
    bios = list(g.get_editor_property("wild_biomes"))
    # (the entries: their materials as they were before any of ours (recorded when they have none of ours) are their sources, a slot with
    # none its mesh's own; 977 wind's copies are sources like any other (their offset is kept in the blend's copy))
    plan = []
    for bi, B in enumerate(bios):
        bn = str(B.get_editor_property("name"))
        if which != "all" and bn not in which: continue
        for fi, F in enumerate(B.get_editor_property("foliage")):
            m = F.get_editor_property("mesh")
            if not m or str(F.get_editor_property("kind")) not in kinds or int(F.get_editor_property("crop")) >= 0: continue
            key = f"{bn}|{fi}|{pkg(m)}"
            cur = [x.get_path_name() if x else "" for x in F.get_editor_property("materials")]
            if not any(c_.startswith(B28 + "/") for c_ in cur): before["entries"][key] = cur
            plan.append((bi, fi, key, m))
    b28_save_before(before)      # (written before anything changes: blend_off can always put it back)
    new_of, by_feed, failed = {}, {}, []
    for bi, fi, key, m in plan:
        rec = before["entries"].get(key, [])
        ov = [unreal.load_asset(p_) if p_ else None for p_ in rec]
        srcs = [(ov[i] if i < len(ov) and ov[i] else s) for i, s in enumerate(mesh_slots(m))]
        hcm = max(step, int(round(max(1.0, m.get_bounding_box().max.z) / step)) * step)
        new, n_ok = [], 0
        for s in srcs:
            b = s.get_base_material() if s else None
            bc = b28_base_copy(b) if b else None
            c = b28_top(s, bc, hcm, cfg) if bc else None
            new.append(c or s); n_ok += 1 if c else 0
        if n_ok == 0: failed.append(key)
        new_of[(bi, fi)] = (new if n_ok else None, rec)
    n_set = 0
    for bi, B in enumerate(bios):
        fol = list(B.get_editor_property("foliage")); ch = False
        for fi, F in enumerate(fol):
            if (bi, fi) not in new_of: continue
            new, rec = new_of[(bi, fi)]
            if new is None:
                F.set_editor_property("materials", [unreal.load_asset(p_) if p_ else None for p_ in rec]); F.set_editor_property("blend28", False)
            else:
                F.set_editor_property("materials", new); F.set_editor_property("blend28", True); n_set += 1
            fol[fi] = F; ch = True
        if ch: B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    nsw = b28_wind_set(g)
    g.modify(); les.save_current_level()
    for k_, v_ in B28_STATS["feeds"].items():
        kind = str(v_).split("|")[0] if v_ else "-"
        by_feed[kind] = by_feed.get(kind, 0) + 1
    REPORT.append(f"blend: {len(plan)} entries of {sorted(kinds)}, {n_set} marked, {len(failed)} left as they were {failed[:8]}; "
                  f"{B28_STATS['bases_made']} bases made ({by_feed}) and {B28_STATS['bases_kept']} kept, {B28_STATS['instances']} instances; "
                  f"swaying set {nsw if nsw else 'not made by 977 wind: left'}")
    for nm_, fd in sorted(B28_STATS["feeds"].items()): REPORT.append(f"blend: base {nm_}: fed by {fd}")
    if B28_STATS["errors"]: REPORT.append("blend: ERRORS " + " | ".join(B28_STATS["errors"]))
    # (the level loaded again: what it holds)
    try: les.load_level(MAP)
    except Exception as e: REPORT.append(f"blend: the level not loaded again ({e}): read from the open one")
    g = next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))
    by, mism = {}, []
    for B in g.get_editor_property("wild_biomes"):
        bn = str(B.get_editor_property("name"))
        for F in B.get_editor_property("foliage"):
            mk = bool(F.get_editor_property("blend28"))
            ours = any(x and x.get_path_name().startswith(B28 + "/") for x in F.get_editor_property("materials"))
            if mk: by[bn] = by.get(bn, 0) + 1
            if mk != ours: mism.append(f"{bn}:{F.get_editor_property('mesh').get_name() if F.get_editor_property('mesh') else '-'}")
    REPORT.append(f"blend: read back: marked entries by biome {by}; marked without copies or copies unmarked {mism[:8]}")
    if sum(by.values()) != n_set or mism:
        raise RuntimeError("977 blend: the level read back other than written")


def blend_off():
    g = generator()
    before = b28_load_before()
    bios = list(g.get_editor_property("wild_biomes")); n, lost = 0, 0
    for bi, B in enumerate(bios):
        bn = str(B.get_editor_property("name"))
        fol = list(B.get_editor_property("foliage")); ch = False
        for fi, F in enumerate(fol):
            m = F.get_editor_property("mesh")
            cur = [x.get_path_name() if x else "" for x in F.get_editor_property("materials")]
            ours = any(c_.startswith(B28 + "/") for c_ in cur)
            if not m or not (ours or F.get_editor_property("blend28")): continue
            if ours:
                rec = before["entries"].get(f"{bn}|{fi}|{pkg(m)}")
                if rec is None: rec = [("" if c_.startswith(B28 + "/") else c_) for c_ in cur]; lost += 1
                F.set_editor_property("materials", [unreal.load_asset(p_) if p_ else None for p_ in rec])
            F.set_editor_property("blend28", False); fol[fi] = F; ch = True; n += 1
        if ch: B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)
    nsw = b28_wind_set(g)
    g.modify(); les.save_current_level()
    REPORT.append(f"blend_off: {n} entries given their materials back and unmarked ({lost} with no record: the mesh's own); swaying set {nsw}")


# ================================================================================================ PR 15: PCG at run time
PCG28_DIR = D + "/PCG28"
PCG28_KINDS = ("tree", "bush", "grass", "flower", "reed", "rock", "ice", "log")


def pcg28_add_node(graph, cls):
    """975's: a node of the class and its settings (add_node_of_type gives a tuple or the node, by the engine's version)"""
    r = graph.add_node_of_type(cls)
    if isinstance(r, (tuple, list)):
        node = next((x for x in r if isinstance(x, unreal.PCGNode)), None)
        st = next((x for x in r if isinstance(x, unreal.PCGSettings)), None)
    else:
        node, st = r, None
    if node and not st:
        try: st = node.get_settings()
        except Exception: st = None
    return node, st


def pcg28_kinds():
    arg = next((a for a in sys.argv[2:] if a.startswith("kinds=")), "kinds=grass,flower")
    ks = [k.strip().lower() for k in arg.split("=", 1)[1].split(",") if k.strip()]
    bad = [k for k in ks if k not in PCG28_KINDS]
    if bad or not ks: raise RuntimeError(f"977 pcg: kinds {bad or ks} not among {PCG28_KINDS}")
    return ks


def pcg28_graph(kind):
    """the kind's graph: points -> spawn -> output, both nodes' Kind set; kept when it exists (rebuild: a new name)"""
    name = f"PCG_W28_{kind}"; path = f"{PCG28_DIR}/{name}"
    if eal.does_asset_exist(path) and not REBUILD:
        return unreal.load_asset(path), "kept"
    if eal.does_asset_exist(path): name += "_r" + format(zlib.crc32(str(random.random()).encode()) & 0xFFFF, "04x"); path = f"{PCG28_DIR}/{name}"
    gph = at.create_asset(name, PCG28_DIR, unreal.PCGGraph, unreal.PCGGraphFactory())
    if not gph: raise RuntimeError(f"977 pcg: {path} not created")
    pts, pst = pcg28_add_node(gph, unreal.RDWildPcgPoints28Settings)
    spn, sps = pcg28_add_node(gph, unreal.RDWildPcgSpawn28Settings)
    if not (pts and pst and spn and sps): raise RuntimeError(f"977 pcg: {name}: the nodes not made ({pts}, {pst}, {spn}, {sps})")
    pst.set_editor_property("kind", kind); sps.set_editor_property("kind", kind)
    gph.add_edge(pts, "Out", spn, "In")
    gph.add_edge(spn, "Out", gph.get_output_node(), "Out")
    eal.save_loaded_asset(gph, False)
    return gph, "made"


def pcg():
    if not hasattr(unreal, "PCGGraph"): raise RuntimeError("977 pcg: no PCG in Python (is the PCG plugin enabled?)")
    if not hasattr(unreal, "RDWildPcgPoints28Settings"): raise RuntimeError("977 pcg: no RDWildPcgPoints28Settings: the C++ of PR 15 (RD/RDList28m.cpp) is not built")
    g = generator()
    ks = pcg28_kinds()
    if not eal.does_directory_exist(PCG28_DIR): eal.make_directory(PCG28_DIR)
    # (the entries each kind would take, from the generator's table: a kind with no entry is said, not refused)
    n_by = {k: 0 for k in ks}
    for B in g.get_editor_property("wild_biomes"):
        for F in B.get_editor_property("foliage"):
            k = str(F.get_editor_property("kind")).lower()
            if k in n_by and int(F.get_editor_property("crop")) < 0: n_by[k] += 1
    graphs, how = [], []
    for k in ks:
        gr, h = pcg28_graph(k); graphs.append(gr); how.append(f"{k} {h} ({gr.get_name()}, {n_by[k]} entries)")
    g.set_editor_property("wild_pcg_kinds28", ks)
    g.set_editor_property("wild_pcg_graphs28", graphs)
    g.modify(); les.save_current_level()
    # (read back from the level as saved)
    rk = [str(x) for x in g.get_editor_property("wild_pcg_kinds28")]
    rg = [x.get_path_name() if x else None for x in g.get_editor_property("wild_pcg_graphs28")]
    if rk != ks or len(rg) != len(ks) or None in rg: raise RuntimeError(f"977 pcg: read back {rk} {rg} against {ks}")
    try: info = str(g.get_wild_pcg28_info())
    except Exception as e_: info = f"(GetWildPcg28Info: {str(e_)[:80]})"
    REPORT.append("pcg: " + "; ".join(how) + f"; the generator's info {info} (switch|kinds|graphs|entries covered|left to C++|max at once)")


def pcg_off():
    g = generator()
    g.set_editor_property("wild_pcg_kinds28", [])
    g.set_editor_property("wild_pcg_graphs28", [])
    g.modify(); les.save_current_level()
    REPORT.append("pcg_off: the generator's kinds and graphs emptied")


for part in PARTS:
    if part == "layers": layers()
    elif part == "trails": trails()
    elif part == "decals": decals()
    elif part == "wind": wind()
    elif part == "wind_off": wind_off()
    elif part == "forests": forests()
    elif part == "farms": farms()
    elif part == "farmyard": farmyard()
    elif part == "meadows": meadows()
    elif part == "savannah": savannah()
    elif part == "jungle": jungle()
    elif part == "blend": blend()
    elif part == "blend_off": blend_off()
    elif part == "pcg": pcg()
    elif part == "pcg_off": pcg_off()
    elif part == "jungle_sheet": jungle_sheet(sys.argv[2] if len(sys.argv) > 2 else os.path.join(REPO, "renders", "jungle28_sheet"))
    elif part == "rebuild": continue
    else: raise RuntimeError(f"977: unknown part {part!r}")

print("977 " + " | ".join(REPORT))
del les, ues, eas, eal, MEL, at, AR, DEP_OPT
BASES.clear(); COPIES.clear(); B28_BASES.clear(); B28_COPIES.clear(); B28_TOPS.clear()
gc.collect()

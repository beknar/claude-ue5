"""962: the user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), PR 1: the dungeon's assets, by part.

    962_improvements24.py fade      faded copies of the master materials a faded body uses: the prisoners' and cave travellers' bodies (every
        dungeon map's PrisonerDefs, their parts), the sixty dyed peasants (SourceArt/list21/peasants21.json: their bodies, parts and the M_P21_*
        dyed copies) and list 23's modern vendor bodies (SourceArt/list23/vendors23.json's candidates, their Separate parts, the M_V23_* copies),
        for the squares' crowd of PR 6 too (and SourceArt/list24/crowd24.json's looks once 963 squares24 crowd has written it). Each copy (/Game/RandomDungeon/List24/M_F24c_<name>_<crc of its path>) is the master duplicated
        with a scalar "Fade" (1 shown, 0 gone) through a screen-door of our own (a Custom node: a pixel drawn while Fade is over its hash) into
        the opacity mask (a mask the master had is kept under it), blend mode masked (a translucent master: its opacity times Fade), used with
        skeletal meshes. (The first copies, M_F24_*, went through the engine's DitherTemporalAA and did nothing in PR 1's run: left unused.)
        Its compile is checked in the editor's log (Substrate: "Failed to compile" after its marker; the instruction count is no proof). The
        map master -> copy is written as the generator's FadeMasters24 on every dungeon map and brokenspire. A copy is made once ("rebuild" in
        the parts makes them again); then 869 (their usages for the package).
    962_improvements24.py fadecheck the log read again for the copies' compile errors (shaders finish after the stage)
    962_improvements24.py doors [<dir>]   the dungeon's arched doorway (MysticDungeon SM_Wall_Entrance_A, the generator's Doorway piece through
        its Adjust) measured: its triangles laid flat on the wall's plane, a floor strip under them, the empty region round the doorway's
        middle flood-filled: its width and its arch's underside across it (DoorArch24 on the generator, for the test). The leaf is made from
        it (made_leaf: no pack's arched leaf fitted in PR 1's run): the arch's half profile from the jamb to the middle line extruded 8 cm with
        Geometry Script, 2 cm into the jamb and the stone, box-projected UVs, a door's wood, a box as its collision
        (/Game/RandomDungeon/List24/SM_RD_ArchLeaf24, made again in place on a later run). "candidates" in the parts weighs the packs' leaves
        instead (each measured on its broad face, a whole arched door cut at its middle, fitted and scored; the table printed). It is laid
        as DoorLeaf (the leaf spans +Y from its hinge at the jamb, the second leaf the mirror: ARDSection::AddDoor) on every map whose Doorway
        is the arch; a themed doorway of another mesh keeps the old leaf (<Theme>.DoorLeaf) unless it is arched too (then one made for it); the
        old leaf kept as DoorLeaf.Old24. Each dungeon map's start section built again. <dir>: a picture of the leaves in the doorway
        (doors24_front.png, doors24_back.png) taken on the scratch level first. Writes SourceArt/list24/doors24.json.
    962_improvements24.py table     the bare prep table (890's SM_Kit_PrepTableBare: Geometry Script's copy, no simple shapes, its trace flag
        the default: nothing a pawn meets) given its own triangles as its collision (complex as simple); its body setup printed before and
        after; every map's PrepTable piece's collision flag printed (set on). Instances take the mesh's collision: no build again.
Run on the editor with any level open (it opens each map and saves it). The parts: comma separated, then the folder for doors' pictures."""
import os, sys, json, gc, math, re, zlib
import unreal

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
PICS = sys.argv[2] if len(sys.argv) > 2 else ""
REPORT = []
eal = unreal.EditorAssetLibrary
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MEL = unreal.MaterialEditingLibrary
V = unreal.Vector
MAPS = "/Game/RandomDungeon/Maps/"
DUNGEON_MAPS = ("mistward_castle", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "caves", "bunkers", "martial_arts")
FADE_MAPS = DUNGEON_MAPS + ("brokenspire",)
SA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt")
L24 = "/Game/RandomDungeon/List24"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
DOORWAY_MESH = "SM_Wall_Entrance_A"
CELL = 2.0


def open_map(m):
    path = MAPS + m
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(path + "."):
        # (5.9's load_level takes no unsaved-changes policy: the scratch level, left empty by the pictures, is saved first so the load
        # is not refused)
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(path)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(path + "."), w.get_path_name()
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def each(maps, fn, label, save=True):
    for m in maps:
        if not eal.does_asset_exist(MAPS + m): REPORT.append(f"{label}: no map {m}"); continue
        g = open_map(m)
        what = fn(g, m)
        if save: g.modify(); les.save_current_level()
        # (the generator let go before the next map loads: one left in a variable made a load fatal (PR #78's review))
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        REPORT.append(f"962 {label} {m}: {what}")


def folder(p):
    if not eal.does_directory_exist(p): eal.make_directory(p)


def crc(s): return format(zlib.crc32(s.encode("utf-8")) & 0xffffffff, "08x")


def apath(o): return o.get_path_name().split(".")[0]


# ================================================================================================ fade
def parts_of(mesh):
    """a headless body's Separate folder's head, hair, beard and moustache (953's rule)"""
    out = []
    p = apath(mesh)
    if "/Full/" not in p: return out
    base_dir = p.rsplit("/Full/", 1)[0] + "/Separate/"
    stem = mesh.get_name().split("_Full_")[0]
    for part in ("_Head", "_Hair", "_Beard", "_Mustache"):
        if eal.does_asset_exist(base_dir + stem + part): out.append(unreal.load_asset(base_dir + stem + part))
    return out


def mesh_masters(m, out, why):
    if not isinstance(m, unreal.SkeletalMesh): return
    for sm in m.get_editor_property("materials"):
        mi = sm.material_interface
        b = mi.get_base_material() if mi else None
        if b: out.setdefault(apath(b), set()).add(why)


def gather_masters():
    """every master a faded body may draw with: path -> the bodies' kinds that use it"""
    out = {}
    # (the prisoners and travellers: each dungeon map's own PrisonerDefs (read only, nothing saved))
    def read(g, m):
        n = 0
        for d in g.get_editor_property("prisoner_defs"):
            mesh_masters(d.get_editor_property("mesh"), out, "prisoner"); n += 1
            for p in d.get_editor_property("parts"): mesh_masters(p, out, "prisoner")
        return f"{n} prisoner defs"
    each(DUNGEON_MAPS, read, "fade read", save=False)
    # (the sixty peasants: their bodies' slots, their dyed copies' masters (the M_P21_* materials themselves))
    pj = os.path.join(SA, "list21", "peasants21.json")
    if os.path.exists(pj):
        for lk in json.load(open(pj, encoding="utf-8"))["looks"]:
            mesh_masters(unreal.load_asset(lk["mesh"]), out, "peasant")
            for pp in lk.get("parts", []): mesh_masters(unreal.load_asset(pp), out, "peasant")
            for sw in lk.get("swaps", []):
                mi = unreal.load_asset(sw["material"]); b = mi.get_base_material() if mi else None
                if b: out.setdefault(apath(b), set()).add("peasant")
    else: REPORT.append(f"fade: no {pj}")
    # (list 23's modern vendors: their bodies, parts, the M_V23_* copies)
    vj = os.path.join(SA, "list23", "vendors23.json")
    if os.path.exists(vj):
        for c in json.load(open(vj, encoding="utf-8")).get("candidates", []):
            m = unreal.load_asset(c["mesh"] if isinstance(c, dict) else c)
            mesh_masters(m, out, "vendor23")
            if m: [mesh_masters(p, out, "vendor23") for p in parts_of(m)]
    else: REPORT.append(f"fade: no {vj}")
    # (PR 6's crowd (963 squares24 crowd): its looks' bodies, parts and dyes, the cities' own townsfolk among them)
    cj = os.path.join(SA, "list24", "crowd24.json")
    if os.path.exists(cj):
        for lk in json.load(open(cj, encoding="utf-8"))["looks"]:
            mesh_masters(unreal.load_asset(lk["mesh"]), out, "crowd")
            for pp in lk.get("parts", []): mesh_masters(unreal.load_asset(pp), out, "crowd")
            for sw in lk.get("swaps", []):
                mi = unreal.load_asset(sw["material"]); b = mi.get_base_material() if mi else None
                if b: out.setdefault(apath(b), set()).add("crowd")
    else: REPORT.append(f"fade: no {cj} (963 squares24 crowd makes it; run 962 fade again after it)")
    for d in ("/Game/RandomDungeon/Vendors23", "/Game/RandomDungeon/Peasants21"):
        if not eal.does_directory_exist(d): continue
        for p in eal.list_assets(d, recursive=True, include_folder=False):
            n = p.split("/")[-1].split(".")[0]
            if n.startswith(("M_V23_", "M_P21_")):
                a = unreal.load_asset(p)
                if isinstance(a, unreal.Material): out.setdefault(apath(a), set()).add("dyed")
    return out


# (b: the screen-door of our own, PR 1's run; the first copies, M_F24_*, went through DitherTemporalAA and did nothing. c: g24's run: the
# prisoners' skin, hair and eyes still drawn at Fade 0 (the clothes gone): the skin's master was saved "masked but assumed opaque" (its mask
# unconnected), which the copy kept, so the engine drew it opaque and never read the new mask; the hair's and eyes' own masks are
# DitherTemporalAA's, which goes below 0 and is clipped at 0, so the fade's 0 under their Min was not below the clip. The screen-door now
# gives -1 where it hides (below any clip value) and the copies are cleared of "assumed opaque")
FADE_V = "c"


def faded_copy(src, rebuild):
    """the master copied with its Fade (see the docstring); its name and the log's marker"""
    # (FADE_V: a new graph is made under new names (the maps' FadeMasters24 point at the old ones until written again: never deleted under them))
    name = f"M_F24{FADE_V}_{src.get_name()}_{crc(apath(src))}"
    path = f"{L24}/{name}"
    if eal.does_asset_exist(path):
        if not rebuild: return unreal.load_asset(path), name, False
        eal.delete_asset(path)
    m = eal.duplicate_asset(apath(src), path)
    assert m, ("no copy", apath(src))
    bm = m.get_editor_property("blend_mode")
    fade = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 900)
    fade.set_editor_property("parameter_name", "Fade"); fade.set_editor_property("default_value", 1.0)
    translucent = bm in (unreal.BlendMode.BLEND_TRANSLUCENT, unreal.BlendMode.BLEND_ADDITIVE, unreal.BlendMode.BLEND_MODULATE)
    if translucent:
        node = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_OPACITY)
        mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 900)
        if node: assert MEL.connect_material_expressions(node, MEL.get_material_property_input_node_output_name(m, unreal.MaterialProperty.MP_OPACITY), mul, "A")
        else: mul.set_editor_property("const_a", 1.0)
        assert MEL.connect_material_expressions(fade, "", mul, "B")
        assert MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_OPACITY)
    else:
        # (PR 1's run: through the engine's DitherTemporalAA, gated by ceil and floor of Fade, the prisoners' pixels never fell (3341 at 1,
        # 3559 at 0.006) with their slots on the copies: the dither's pins are not what they were guessed to be. A screen-door of our own: a
        # pixel is drawn while Fade is over its hash (0 none, 1 all), 1 or -1 into the mask: below any clip value (g24: the hair's is 0))
        dith = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -600, 900)
        dith.set_editor_property("code", "float2 p = floor(Parameters.SvPosition.xy);\nfloat n = frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453);\nreturn Fade > n ? 1.0 : -1.0;")
        dith.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        dith.set_editor_property("description", "RDFade24")
        ci = unreal.CustomInput(); ci.set_editor_property("input_name", "Fade"); dith.set_editor_property("inputs", [ci])
        assert MEL.connect_material_expressions(fade, "", dith, "Fade") or MEL.connect_material_expressions(fade, "", dith, ""), "the fade's pin"
        mx = dith
        out = mx
        node = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_OPACITY_MASK)
        if m.get_editor_property("use_material_attributes"):
            REPORT.append(f"fade: WARNING {name} uses material attributes: its root's opacity mask is not read, the fade does nothing")
        if node and bm == unreal.BlendMode.BLEND_MASKED:
            # (its own mask (hair cards, lashes) kept under the fade)
            keep = MEL.create_material_expression(m, unreal.MaterialExpressionMin, -200, 950)
            assert MEL.connect_material_expressions(node, MEL.get_material_property_input_node_output_name(m, unreal.MaterialProperty.MP_OPACITY_MASK), keep, "A")
            assert MEL.connect_material_expressions(mx, "", keep, "B")
            out = keep
        assert MEL.connect_material_property(out, "", unreal.MaterialProperty.MP_OPACITY_MASK)
        if bm != unreal.BlendMode.BLEND_MASKED: m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        # (a masked material saved "assumed opaque" is drawn opaque whatever its mask: cleared, g24's skin)
        was_opaque = unreal.RDDungeonGenerator.masked_not_opaque24(m)
        back = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_OPACITY_MASK)
        REPORT.append(f"fade: {name}: its own mask {'kept under the fade' if out is not mx else 'none'}, the root's opacity mask now "
                      f"{back.get_class().get_name() if back else None}, clip {m.get_editor_property('opacity_mask_clip_value')} (the master's "
                      f"{src.get_editor_property('opacity_mask_clip_value')}), shading {str(m.get_editor_property('shading_model')).split('.')[-1]}"
                      f"{', was assumed opaque: cleared' if was_opaque else ''}")
        assert back is not None and back.get_name() == out.get_name(), f"962 fade: {name}'s opacity mask not wired"
    m.set_editor_property("used_with_skeletal_mesh", True)
    unreal.log(f"RD962 FADE COMPILE {name}")
    MEL.recompile_material(m)
    eal.save_loaded_asset(m, False)
    return m, name, True


def log_path():
    d = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_log_dir())
    return os.path.join(d, "claude_ue5.log")


def log_errors(names, offset=0):
    """the log's compile errors that name one of the copies (after offset bytes)"""
    p = log_path(); out = []
    if not os.path.exists(p): return ["no log " + p]
    with open(p, "r", encoding="utf-8", errors="replace") as f:
        f.seek(offset)
        for line in f:
            bad = "Failed to compile" in line or ("error" in line.lower() and "M_F24" in line)
            if bad and any(n in line for n in names): out.append(line.strip()[:300])
    return out


def fade():
    folder(L24)
    rebuild = "rebuild" in ARGS
    masters = gather_masters()
    REPORT.append(f"fade: {len(masters)} masters: " + ", ".join(f"{p.split('/')[-1]} ({'+'.join(sorted(w))})" for p, w in sorted(masters.items())))
    off = os.path.getsize(log_path()) if os.path.exists(log_path()) else 0
    mapping = {}; names = []; made = 0
    for p in sorted(masters):
        src = unreal.load_asset(p)
        if not isinstance(src, unreal.Material): REPORT.append(f"fade: {p} is no material"); continue
        if "/Engine/" in p or not p.startswith("/Game/"):
            REPORT.append(f"fade: {p} is not the project's: left out"); continue
        m, name, new = faded_copy(src, rebuild)
        made += 1 if new else 0
        names.append(name); mapping[p] = m
        st = MEL.get_statistics(m)
        REPORT.append(f"fade: {name} <- {src.get_name()} blend {str(src.get_editor_property('blend_mode')).split('.')[-1]} -> "
                      f"{str(m.get_editor_property('blend_mode')).split('.')[-1]}, {st.num_pixel_shader_instructions} pixel instructions{' (made now)' if new else ''}")
    errs = log_errors(names, off)
    REPORT.append(f"fade: {made} copies made, {len(mapping)} in all; compile errors in the log so far: {len(errs)}")
    for e in errs[:20]: REPORT.append("  " + e)
    assert not errs, "962 fade: copies failed to compile (see above)"

    def write(g, m):
        fm = unreal.Map(unreal.MaterialInterface, unreal.MaterialInterface)
        for p, c in mapping.items(): fm[unreal.load_asset(p)] = c
        g.set_editor_property("fade_masters24", fm)
        return f"{len(g.get_editor_property('fade_masters24'))} masters"
    each(FADE_MAPS, write, "fade")
    REPORT.append("fade: run '962 fadecheck' once the shaders have finished (the log is read again), then 869")


def fadecheck():
    names = [p.split("/")[-1].split(".")[0] for p in eal.list_assets(L24, recursive=False, include_folder=False) if "/M_F24" in p] if eal.does_directory_exist(L24) else []
    errs = log_errors(names)
    REPORT.append(f"fadecheck: {len(names)} copies, {len(errs)} compile errors naming them in {log_path()}")
    for e in errs[:30]: REPORT.append("  " + e)


# ================================================================================================ doors
def tris_of(mesh, xf=None):
    """the mesh's triangles (LOD 0, every section) as (x, y, z) triples, through xf if given (951's)"""
    out = []
    for s in range(mesh.get_num_sections(0)):
        r = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, s)
        vs, ts = r[0], r[1]
        P = [xf.transform_location(v) if xf else v for v in vs]
        P = [(p.x, p.y, p.z) for p in P]
        for i in range(0, len(ts) - 2, 3): out.append((P[ts[i]], P[ts[i + 1]], P[ts[i + 2]]))
    return out


def raster(tris, u_of, v_of, extra=()):
    """triangles laid flat by (u, v) on a CELL grid: (full bytes, u0, v0, nu, nv)"""
    tt = list(tris) + list(extra)
    us = [u_of(p) for t in tt for p in t]; vs = [v_of(p) for t in tt for p in t]
    u0, v0 = min(us) - CELL * 2, min(vs) - CELL * 2
    nu, nv = int((max(us) - u0) / CELL) + 4, int((max(vs) - v0) / CELL) + 4
    full = bytearray(nu * nv)
    for t in tt:
        a = [((u_of(p) - u0) / CELL, (v_of(p) - v0) / CELL) for p in t]
        (ax, ay), (bx, by), (cx, cy) = a
        den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        i0, i1 = int(min(ax, bx, cx)), int(max(ax, bx, cx)) + 1
        j0, j1 = int(min(ay, by, cy)), int(max(ay, by, cy)) + 1
        if abs(den) < 1e-6:
            n = max(i1 - i0, j1 - j0, 1) * 2
            for (px, py), (qx, qy) in ((a[0], a[1]), (a[1], a[2]), (a[0], a[2])):
                for k in range(n + 1):
                    x, y = px + (qx - px) * k / n, py + (qy - py) * k / n
                    if 0 <= int(x) < nu and 0 <= int(y) < nv: full[int(x) * nv + int(y)] = 1
            continue
        for i in range(max(0, i0), min(nu, i1 + 1)):
            for j in range(max(0, j0), min(nv, j1 + 1)):
                x, y = i + 0.5, j + 0.5
                l1 = ((by - cy) * (x - cx) + (cx - bx) * (y - cy)) / den
                l2 = ((cy - ay) * (x - cx) + (ax - cx) * (y - cy)) / den
                if l1 >= -0.05 and l2 >= -0.05 and l1 + l2 <= 1.05: full[i * nv + j] = 1
    return full, u0, v0, nu, nv


def opening(mesh, adjust):
    """the doorway's opening in the piece's frame (across = y, up = z): {u0, u1, apex, profile [(u, top)], arched}; None if no enclosed opening"""
    tr = tris_of(mesh, adjust)
    ys = [p[1] for t in tr for p in t]; zs = [p[2] for t in tr for p in t]
    zmin = min(zs)
    # (a floor strip under the whole width: the doorway's foot is open, so the opening is enclosed only with it)
    a, b = min(ys) - 20.0, max(ys) + 20.0
    strip = [((0, a, zmin - 30.0), (0, b, zmin - 30.0), (0, b, zmin + 1.0)), ((0, a, zmin - 30.0), (0, b, zmin + 1.0), (0, a, zmin + 1.0))]
    full, u0, v0, nu, nv = raster(tr, lambda p: p[1], lambda p: p[2], strip)
    # (the seed: the doorway's middle 60 cm up; else the nearest empty cell up the middle)
    si = int((0.0 - u0) / CELL); sj = int((zmin + 60.0 - v0) / CELL)
    while sj < nv - 1 and full[si * nv + sj]: sj += 1
    if full[si * nv + sj]: return None
    seen = bytearray(nu * nv); st = [si * nv + sj]; seen[st[0]] = 1; cells = []; edge = False
    while st:
        c = st.pop(); cells.append(c); i, j = divmod(c, nv)
        if i == 0 or j == 0 or i == nu - 1 or j == nv - 1: edge = True; continue
        for d in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            k = d[0] * nv + d[1]
            if not full[k] and not seen[k]: seen[k] = 1; st.append(k)
    if edge: return {"enclosed": False}
    tops = {}; bottoms = {}
    for c in cells:
        i, j = divmod(c, nv); tops[i] = max(tops.get(i, -1), j); bottoms[i] = min(bottoms.get(i, nv), j)
    floor_j = int((zmin + 2.0 - v0) / CELL) + 1
    cols = sorted(i for i in tops if bottoms[i] <= floor_j + 1)          # (columns that reach the floor: the doorway's width)
    if not cols: return {"enclosed": True, "width": 0}
    ou0 = u0 + cols[0] * CELL; ou1 = u0 + (cols[-1] + 1) * CELL
    prof = [(round(u0 + (i + 0.5) * CELL, 1), round(v0 + (tops[i] + 1) * CELL - zmin, 1)) for i in cols]
    apex = max(t for _, t in prof)
    side = min(prof[1][1] if len(prof) > 1 else prof[0][1], prof[-2][1] if len(prof) > 1 else prof[-1][1])
    return {"enclosed": True, "u0": round(ou0, 1), "u1": round(ou1, 1), "width": round(ou1 - ou0, 1), "apex": apex, "side": side,
            "arched": apex - side > 15.0, "profile": prof, "zmin": round(zmin, 1), "centre": round((ou0 + ou1) / 2, 1)}


def top_at(prof, u):
    """the opening's top at u (the profile's nearest column)"""
    return min(prof, key=lambda p: abs(p[0] - u))[1]


def silhouette(tris):
    """a leaf's silhouette on its broad face (y across, z up) in its own frame: {y0, y1, z0, profile [(y, top)]}"""
    full, u0, v0, nu, nv = raster(tris, lambda p: p[1], lambda p: p[2])
    prof = []
    for i in range(nu):
        col = [j for j in range(nv) if full[i * nv + j]]
        if col: prof.append((u0 + (i + 0.5) * CELL, v0 + (max(col) + 1) * CELL))
    if not prof: return None
    zs = [p[2] for t in tris for p in t]
    z0 = min(zs)
    return {"y0": prof[0][0] - CELL / 2, "y1": prof[-1][0] + CELL / 2, "z0": z0, "profile": [(y, t - z0) for y, t in prof]}


def axes_of(mesh):
    """the thin axis of a leaf (x or y; z is up) and the yaw that turns its broad face across the piece's Y with its thickness along X"""
    b = mesh.get_bounding_box(); ex, ey, ez = b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z
    thin = "x" if ex <= ey else "y"
    return thin, (0.0 if thin == "x" else 90.0), (ex, ey, ez)


def turned(mesh, yaw):
    return tris_of(mesh, unreal.Transform(V(0, 0, 0), unreal.Rotator(roll=0, pitch=0, yaw=yaw), V(1, 1, 1)))


def classify(sil):
    """'half' (top highest at its +Y end), 'half_flip' (at its -Y end), 'whole' (in its middle), 'flat' (no arch)"""
    pr = sil["profile"]; tops = [t for _, t in pr]; hi = max(tops); n = len(pr)
    edge_lo = min(tops[0], tops[-1])
    if hi - edge_lo < 10.0: return "flat"
    k = max(range(n), key=lambda i: (tops[i], -abs(i - n / 2)))
    f = k / max(n - 1, 1)
    if f > 0.8: return "half"
    if f < 0.2: return "half_flip"
    if 0.3 <= f <= 0.7 and abs(tops[0] - tops[-1]) < 0.12 * hi: return "whole"
    return "odd"


def fit_score(sil, half_w, target):
    """the leaf (hinge at its -Y end, apex at +Y) stretched to the opening's half: (score, sy, sz, mean error cm, void share)"""
    w = sil["y1"] - sil["y0"]; pr = sil["profile"]; hi = max(t for _, t in pr)
    sy = half_w / max(w, 1.0); sz = (max(t for _, t in target) + 2.0) / max(hi, 1.0)
    err = 0.0; void = 0; n = 0
    for y, t in target:
        # (the leaf's top at the same place across, stretched)
        yl = sil["y0"] + y / sy
        st = min(pr, key=lambda p: abs(p[0] - yl))[1] * sz
        err += abs(st - t); void += 1 if st < t - 3.0 else 0; n += 1
    err /= max(n, 1); vs = void / max(n, 1)
    score = err + 30.0 * abs(math.log(max(sz / sy, 1e-3))) + 200.0 * vs
    return round(score, 2), sy, sz, round(err, 1), round(vs, 3)


def cut_half(mesh, thin):
    """a whole arched door cut at its middle across its width (Geometry Script): the half as a mesh of its own"""
    dst = f"{L24}/SM_RD_ArchLeaf24_{mesh.get_name()}"
    if eal.does_asset_exist(dst) and "rebuild" not in ARGS: return unreal.load_asset(dst)
    if eal.does_asset_exist(dst): eal.delete_asset(dst)
    b = mesh.get_bounding_box()
    mid = V((b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2, (b.min.z + b.max.z) / 2)
    axis = V(0, 1, 0) if thin == "x" else V(1, 0, 0)          # (the width axis)
    dm = unreal.DynamicMesh()
    dm, oc = unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    frame = unreal.Transform(mid, unreal.MathLibrary.make_rot_from_z(axis), V(1, 1, 1))
    o = unreal.GeometryScriptMeshPlaneCutOptions(); o.set_editor_property("fill_holes", True)
    r = unreal.GeometryScript_MeshBooleans.apply_mesh_plane_cut(dm, frame, o)
    if isinstance(r, tuple): dm = r[0]
    bb = unreal.GeometryScript_MeshQueries.get_mesh_bounding_box(dm)
    w0 = (b.max.y - b.min.y) if thin == "x" else (b.max.x - b.min.x)
    w1 = (bb.max.y - bb.min.y) if thin == "x" else (bb.max.x - bb.min.x)
    assert 0.35 * w0 < w1 < 0.65 * w0, f"962 doors: the cut of {mesh.get_name()} kept {w1:.0f} of {w0:.0f} cm"
    no = unreal.GeometryScriptCreateNewStaticMeshAssetOptions(); no.set_editor_property("enable_nanite", False); no.set_editor_property("enable_collision", True)
    sm, oc2 = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, dst, no)
    assert sm, f"962 doors: no half of {mesh.get_name()} ({oc2})"
    for i, s in enumerate(mesh.static_materials):
        if i < len(sm.static_materials): sm.set_material(i, s.material_interface)
    sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    # (a box as its collision, as a leaf's: the part over the arch stands inside the wall)
    if sme.get_simple_collision_count(sm) == 0: sme.add_simple_collisions(sm, unreal.ScriptCollisionShapeType.BOX)
    eal.save_loaded_asset(sm, only_if_is_dirty=False)
    REPORT.append(f"doors: {mesh.get_name()} cut at its middle -> {sm.get_name()} ({w1:.0f} of {w0:.0f} cm across)")
    return sm


NAMED = ["/Game/HouseForge_01/Meshes/Stone/SM_Reinforced_Door_Arc", "/Game/HouseForge_01/Meshes/Wood/SM_Wood_Door_Arc",
         "/Game/HallowedDepths/Meshes/Modules/SM_Door_Crypt_Var_basedoor", "/Game/HallowedDepths/Meshes/Modules/SM_Door_Chamber_Var_01"]
SKIP = re.compile(r"doorway|frame|wall|open|close|handle|knob|hinge|lock|trim|ring|step|stair|lintel|portal|_way", re.I)
WANT = re.compile(r"arc|arch|round|crypt|chamber|gothic|church|cathedral", re.I)


def candidates():
    out = list(NAMED)
    try:
        ar = unreal.AssetRegistryHelpers.get_asset_registry()
        for ad in ar.get_assets_by_class(unreal.TopLevelAssetPath(package_name="/Script/Engine", asset_name="StaticMesh")):
            n = str(ad.asset_name); pk = str(ad.package_name)
            if not pk.startswith("/Game/") or "/RandomDungeon/" in pk: continue
            if "door" in n.lower() and WANT.search(n) and not SKIP.search(n) and pk not in out: out.append(pk)
    except Exception as e:
        REPORT.append(f"doors: the asset registry's search failed ({e}): the named four only")
    return out[:48]


def evaluate(path, half_w, target):
    """a candidate measured and fitted: its row for the table, and (mesh, yaw, sil, thin, kind) for the piece"""
    m = unreal.load_asset(path)
    if not isinstance(m, unreal.StaticMesh): return {"mesh": path.split("/")[-1], "why": "not found"}, None
    thin, yaw, ex = axes_of(m)
    t = min(ex[0], ex[1]); w = max(ex[0], ex[1])
    if t > 30.0 or t > 0.3 * w: return {"mesh": m.get_name(), "why": f"not a leaf ({ex[0]:.0f} x {ex[1]:.0f} x {ex[2]:.0f})"}, None
    if ex[2] < w * 0.8: return {"mesh": m.get_name(), "why": f"lying down ({ex[0]:.0f} x {ex[1]:.0f} x {ex[2]:.0f})"}, None
    sil = silhouette(turned(m, yaw))
    kind = classify(sil) if sil else "none"
    src = m
    if kind == "half_flip": yaw += 180.0; sil = silhouette(turned(m, yaw)); kind = "half"
    elif kind == "whole":
        try:
            m = cut_half(m, thin)
        except Exception as e:
            return {"mesh": src.get_name(), "why": f"whole door, the cut failed: {e}"}, None
        thin, yaw, ex = axes_of(m)
        sil = silhouette(turned(m, yaw)); k2 = classify(sil)
        if k2 == "half_flip": yaw += 180.0; sil = silhouette(turned(m, yaw)); k2 = "half"
        kind = "whole->" + k2
    if not sil or not kind.endswith("half"): return {"mesh": src.get_name(), "why": f"{kind}: no arched half leaf"}, None
    score, sy, sz, err, vs = fit_score(sil, half_w, target)
    row = {"mesh": src.get_name(), "leaf": m.get_name(), "kind": kind, "size": [round(x) for x in ex], "score": score, "stretch_y": round(sy, 3), "stretch_z": round(sz, 3), "err_cm": err, "void": vs}
    return row, (m, yaw, sil, thin, sy, sz)


def leaf_piece(fit, half_w):
    """the DoorLeaf piece: the leaf's frame (hinge at the origin, the leaf along +Y to half_w, its thickness about x 0, its foot on z 0), the
    stretch in the mesh's own axes"""
    m, yaw, sil, thin, sy, sz = fit
    sc = V(1.0, sy, sz) if thin == "x" else V(sy, 1.0, sz)
    rot = unreal.Rotator(roll=0, pitch=0, yaw=yaw)
    t0 = unreal.Transform(V(0, 0, 0), rot, sc)
    b = m.get_bounding_box()
    pts = [unreal.MathLibrary.transform_location(t0, V(x, y, z)) for x in (b.min.x, b.max.x) for y in (b.min.y, b.max.y) for z in (b.min.z, b.max.z)]
    mn = V(min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)); mx = V(max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts))
    p = unreal.RDPiece()
    p.mesh = m
    p.adjust = unreal.Transform(V(-(mn.x + mx.x) / 2, -mn.y, -mn.z), rot, sc)
    p.size = V(mx.x - mn.x, mx.y - mn.y, mx.z - mn.z)
    p.hinge = V(0.0, half_w, 0.0)
    p.collision = True
    return p


def fit_opening(op, label):
    """the best arched leaf for an opening: (piece, table rows)"""
    half_w = op["width"] / 2.0
    # (the leaf's half of the opening, from the jamb (y 0) to the middle (y half_w), every 4 cm)
    target = [(y, top_at(op["profile"], op["u0"] + y)) for y in [k * 4.0 for k in range(int(half_w / 4.0) + 1)]]
    rows = []; best = None
    for path in candidates():
        row, fit = evaluate(path, half_w, target)
        rows.append(row)
        if fit and (best is None or row["score"] < best[0]["score"]): best = (row, fit)
    rows.sort(key=lambda r: r.get("score", 1e9))
    REPORT.append(f"doors: {label}: {len(rows)} candidates, best first:")
    for r in rows[:16]: REPORT.append("   " + json.dumps(r))
    if not best: return None, rows
    REPORT.append(f"doors: {label}: CHOSEN {best[0]['leaf']} (from {best[0]['mesh']}, {best[0]['kind']}): score {best[0]['score']}, its top {best[0]['err_cm']} cm "
                  f"from the arch on average, {best[0]['void'] * 100:.0f} % of the width short of it, stretched x{best[0]['stretch_y']} across, x{best[0]['stretch_z']} up")
    # (a fit that leaves the arch open or stretches a leaf out of all shape is refused: the old leaf stays)
    if best[0]["void"] > 0.15 or best[0]["err_cm"] > 25.0 or not (0.6 < best[0]["stretch_z"] / best[0]["stretch_y"] < 1.7):
        REPORT.append(f"doors: {label}: the best fits too badly: no change")
        return None, rows
    return leaf_piece(best[1], half_w), rows


def picture(dw, leaf, out):
    """the doorway and its two leaves in the scratch level, shot from both sides in base colour"""
    unreal.EditorLoadingAndSavingUtils.load_map(SCRATCH)
    world = ues.get_editor_world(); O = V(0.0, 0.0, 300000.0); acts = []
    try:
        C = unreal.MathLibrary.compose_transforms          # (A then B, as FTransform's A * B: AddPiece's Adjust * T)
        def X(loc, sc=(1, 1, 1)): return unreal.Transform(V(*loc), unreal.Rotator(roll=0, pitch=0, yaw=0), V(*sc))
        def put(mesh, xf):
            a = eas.spawn_actor_from_class(unreal.StaticMeshActor, O, unreal.Rotator(0, 0, 0)); acts.append(a)
            a.static_mesh_component.set_static_mesh(mesh)
            a.set_actor_transform(C(xf, X((O.x, O.y, O.z))), False, False)
        put(dw.mesh, dw.adjust)
        # (as ARDSection::AddDoor lays them: the first leaf hinged at -half, the second the mirror hinged at +half)
        hw = leaf.hinge.y
        put(leaf.mesh, C(leaf.adjust, X((0, -hw, 0))))
        put(leaf.mesh, C(C(leaf.adjust, X((0, 0, 0), (1, -1, 1))), X((0, hw, 0))))
        os.makedirs(out, exist_ok=True)
        for view, x, yaw in (("front", 450.0, 180.0), ("back", -450.0, 0.0)):
            cam = eas.spawn_actor_from_class(unreal.SceneCapture2D, O + V(x, 0, 170.0), unreal.Rotator(roll=0, pitch=0.0, yaw=yaw))
            try:
                comp = cam.capture_component2d
                rt = unreal.RenderingLibrary.create_render_target2d(world, 640, 640, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
                comp.texture_target = rt; comp.capture_source = unreal.SceneCaptureSource.SCS_BASE_COLOR
                comp.fov_angle = 60.0; comp.capture_every_frame = False; comp.capture_on_movement = False
                comp.primitive_render_mode = unreal.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST
                for a in acts: comp.show_only_actor_components(a)
                for _ in range(3): comp.capture_scene()
                unreal.RenderingLibrary.export_render_target(world, rt, out, f"doors24_{view}.png")
            finally:
                eas.destroy_actor(cam)
        REPORT.append(f"doors: pictures doors24_front.png, doors24_back.png in {out} (shaders compiling draw grey: look again on a second run)")
    finally:
        for a in acts: eas.destroy_actor(a)
        les.save_current_level()          # (empty again)


def is_ours(p):
    m = p.get_editor_property("mesh") if p else None
    return bool(m) and (m.get_name().startswith("SM_RD_ArchLeaf24") or m.get_name() in FIT_MESHES)


LEAF_MATS = ["/Game/HouseForge_01/Meshes/Wood/SM_Wood_Door_Arc", "/Game/HallowedDepths/Meshes/Modules/SM_Door_Crypt_leftdoor"]
THICK = 8.0          # (the made leaf's thickness, cm, about the doorway's middle line)
OVER_SIDE = 2.0      # (into the jamb and up into the arch's stone, cm: no light at its edge)


def gsf(lib, *names):
    """a Geometry Script function by its name in this engine, the first of names it has (5.9 renamed some: PR 1's run); printed once"""
    cls = getattr(unreal, lib, None)
    for n in names:
        f = getattr(cls, n, None) if cls else None
        if f:
            if (lib, n) not in GSF_SAID: GSF_SAID.add((lib, n)); REPORT.append(f"doors: Geometry Script {lib}.{n}")
            return f
    raise AttributeError(f"{lib} has none of {names}: {[x for x in dir(cls) if not x.startswith('_')] if cls else 'no such library'}")


GSF_SAID = set()


def gs_mesh(r, dm):
    """a Geometry Script call's dynamic mesh (some return it, some a tuple with it first, some nothing)"""
    if isinstance(r, tuple): r = r[0] if r else None
    return r if isinstance(r, unreal.DynamicMesh) else dm


def made_leaf(op, name):
    """(PR 1's run: no pack's arched leaf fitted the arch: SM_Wall_Entrance_A's opening is 130 cm wide, 234 to the apex, 192 at its sides; the
    HouseForge arc doors are one thick leaf with their stiles, the church doors left most of it void) a half leaf made with Geometry Script
    from the measured opening: the arch's half profile from the jamb (the hinge, y 0) to the middle line, its top OVER_SIDE into the stone,
    extruded THICK across the wall's middle, box-projected UVs over its face, a door's wood as its material, a box as its collision. The
    mesh's frame is the leaf's (AddDoor: the leaf along +Y from its hinge, its thickness about x 0, its foot on z 0): Adjust identity"""
    half = op["width"] / 2.0 + OVER_SIDE          # (the hinge OVER_SIDE into the jamb, as the old leaf's 70 cm lay 5 into it)
    w = half - 0.05          # (the two leaves meet at the middle line, 1 mm apart)
    def top(y): return top_at(op["profile"], -half + y + op["centre"]) + OVER_SIDE
    ys = sorted(set([round(k * 4.0, 2) for k in range(1, int(w / 4.0) + 1) if k * 4.0 < w] + [round(w, 2)]))
    poly = [(0.0, 0.0), (w, 0.0)] + [(y, top(y)) for y in reversed(ys)] + [(0.0, top(0.0))]
    area = sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1] for i in range(len(poly))) / 2.0
    if area < 0: poly = list(reversed(poly))
    dm = unreal.DynamicMesh()
    po = unreal.GeometryScriptPrimitiveOptions()
    # (counter-clockwise, its first point not repeated at its end)
    ext_fn = gsf("GeometryScript_Primitives", "append_simple_extrude_polygon", "append_simple_extruded_polygon")
    dm = gs_mesh(ext_fn(dm, po, unreal.Transform(), [unreal.Vector2D(x, y) for x, y in poly], THICK, 0, True, unreal.GeometryScriptPrimitiveOriginMode.BASE), dm)
    # (its polygon's x across the leaf, y up, its extrusion z through the wall: turned so x -> Y, y -> Z, z -> X, centred on x 0)
    rot = unreal.MathLibrary.make_rot_from_xz(V(0, 1, 0), V(1, 0, 0))
    dm = gs_mesh(gsf("GeometryScript_MeshTransforms", "transform_mesh")(dm, unreal.Transform(V(-THICK / 2.0, 0, 0), rot, V(1, 1, 1))), dm)
    bb = gsf("GeometryScript_MeshQueries", "get_mesh_bounding_box")(dm)
    ext = (bb.max.x - bb.min.x, bb.max.y - bb.min.y, bb.max.z - bb.min.z)
    REPORT.append(f"doors: {name}'s made box ({bb.min.x:.1f}, {bb.min.y:.1f}, {bb.min.z:.1f}) to ({bb.max.x:.1f}, {bb.max.y:.1f}, {bb.max.z:.1f})")
    assert abs(ext[0] - THICK) < 0.5 and abs(ext[1] - w) < 0.5 and abs(bb.min.y) < 0.5 and abs(bb.min.z) < 0.5 and ext[2] > 150, "962 doors: the made leaf is not in the leaf's frame"
    # (its face's UVs 0..1 across the leaf: a door's picture laid once over it)
    box = unreal.Transform(V(0.0, w / 2.0, ext[2] / 2.0), unreal.Rotator(roll=0, pitch=0, yaw=0), V(ext[0], w, ext[2]))
    try:
        dm = gs_mesh(gsf("GeometryScript_UVs", "set_mesh_u_vs_from_box_projection", "set_mesh_uvs_from_box_projection")(dm, 0, box, unreal.GeometryScriptMeshSelection()), dm)
    except Exception as e: REPORT.append(f"doors: the leaf's UVs not set ({e})")
    try:
        dm = gs_mesh(gsf("GeometryScript_Normals", "set_per_face_normals", "compute_split_normals")(dm), dm)
    except Exception as e: REPORT.append(f"doors: the leaf's normals as made ({e})")
    dst = f"{L24}/{name}"
    if eal.does_asset_exist(dst):
        sm = unreal.load_asset(dst)
        r = gsf("GeometryScript_AssetUtils", "copy_mesh_to_static_mesh")(dm, sm, unreal.GeometryScriptCopyMeshToAssetOptions(), unreal.GeometryScriptMeshWriteLOD())
        REPORT.append(f"doors: {name} made again in place ({r})")
    else:
        no = unreal.GeometryScriptCreateNewStaticMeshAssetOptions(); no.set_editor_property("enable_nanite", False); no.set_editor_property("enable_collision", True)
        r = gsf("GeometryScript_NewAssetUtils", "create_new_static_mesh_asset_from_mesh")(dm, dst, no)
        sm = r[0] if isinstance(r, tuple) else r
        assert sm, f"962 doors: {name} not made ({r})"
    mat = None
    for mp in LEAF_MATS:
        src = unreal.load_asset(mp)
        if isinstance(src, unreal.StaticMesh) and src.get_material(0): mat = src.get_material(0); break
    if mat: sm.set_material(0, mat)
    sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    sme.remove_collisions(sm); sme.add_simple_collisions(sm, unreal.ScriptCollisionShapeType.BOX)
    eal.save_loaded_asset(sm, only_if_is_dirty=False)
    b2 = sm.get_bounding_box()
    p = unreal.RDPiece()
    p.mesh = sm
    p.adjust = unreal.Transform()
    p.size = V(THICK, w, ext[2])
    p.hinge = V(0.0, half, 0.0)
    p.collision = True
    REPORT.append(f"doors: made {name}: {len(poly)} points, {THICK:.0f} x {w:.1f} x {ext[2]:.1f} cm (the jamb {top(0):.0f} cm high, the middle {top(w):.0f}), hinge {half:.1f} "
                  f"from the middle, its asset's box z {b2.min.z:.1f}..{b2.max.z:.1f}, material {mat.get_name() if mat else None}, {sme.get_simple_collision_count(sm)} box")
    return p


FIT_MESHES = set()
DOORS = {}


def doors_plan():
    """the main doorway's opening and its leaf, from the castle's table (every map's Doorway is the castle's or its copy)"""
    g = open_map("mistward_castle")
    P = g.get_editor_property("pieces")
    dw = P.get(unreal.Name("Doorway"))
    assert dw and dw.mesh, "962 doors: the castle has no Doorway piece"
    op = opening(dw.mesh, dw.adjust)
    assert op and op.get("enclosed") and op.get("width", 0) > 60, f"962 doors: no opening found in {dw.mesh.get_name()}: {op}"
    REPORT.append(f"doors: {dw.mesh.get_name()}'s opening {op['width']} cm wide ({op['u0']} to {op['u1']}, its middle {op['centre']} cm off the piece's), "
                  f"{op['apex']} cm to the arch's top, {op['side']} at its sides: {'arched' if op['arched'] else 'square'}")
    if abs(op["centre"]) > 3.0: REPORT.append("doors: WARNING the opening's middle is off the piece's middle: the leaves meet off its middle")
    old = P.get(unreal.Name("DoorLeaf.Old24")) or P.get(unreal.Name("DoorLeaf"))
    REPORT.append(f"doors: the old leaf {old.mesh.get_name() if old and old.mesh else None}, hinge {old.hinge if old else None}, size {old.size if old else None}")
    # (PR 1's run: no pack's leaf fitted (all refused): the leaf is made from the opening; "candidates" in the parts weighs the packs' again)
    if not op["arched"]: leaf, rows = None, []
    elif "candidates" in ARGS: leaf, rows = fit_opening(op, dw.mesh.get_name())
    else: leaf, rows = made_leaf(op, "SM_RD_ArchLeaf24"), []
    DOORS["main"] = {"mesh": apath(dw.mesh), "opening": {k: v for k, v in op.items() if k != "profile"}, "profile": op["profile"], "rows": rows,
                     "leaf": apath(leaf.mesh) if leaf else None}
    if leaf: FIT_MESHES.add(leaf.mesh.get_name())
    g = None; gc.collect()
    return dw, op, leaf


def doors_map(g, m, main_dw, op, leaf):
    P = g.get_editor_property("pieces")
    dw = P.get(unreal.Name("Doorway"))
    if not dw or not dw.mesh: return "no Doorway piece"
    if dw.mesh.get_name() != main_dw.mesh.get_name(): return f"its Doorway is {dw.mesh.get_name()}: left as it is"
    old = P.get(unreal.Name("DoorLeaf.Old24"))
    if old is None:
        cur = P.get(unreal.Name("DoorLeaf"))
        if cur is None: return "no DoorLeaf piece"
        old = unreal.RDPiece(); old.import_text(cur.export_text()); P[unreal.Name("DoorLeaf.Old24")] = old
    what = {}
    if leaf:
        q = unreal.RDPiece(); q.import_text(leaf.export_text()); P[unreal.Name("DoorLeaf")] = q; what["DoorLeaf"] = leaf.mesh.get_name()
    # (a themed doorway of another mesh with no leaf of its theme: the old leaf (square), or one fitted to its own arch)
    for k in list(P.keys()):
        n = str(k)
        if not n.endswith(".Doorway") or n.count(".") != 1: continue
        th = n.split(".")[0]; tdw = P[k]
        tl = P.get(unreal.Name(f"{th}.DoorLeaf"))
        tl_name = tl.mesh.get_name() if tl is not None and tl.mesh else None
        # (a theme with a leaf of its own (the office's, the alien's) is left alone; one this stage gave (an arched leaf or the old one) is
        # made again)
        if tl is not None and not is_ours(tl) and tl_name != (old.mesh.get_name() if old.mesh else None): continue
        if not tdw.mesh or tdw.mesh.get_name() == main_dw.mesh.get_name(): continue          # (the same arch: the plain DoorLeaf serves it)
        top = opening(tdw.mesh, tdw.adjust)
        if top and top.get("enclosed") and top.get("arched") and top.get("width", 0) > 60:
            tleaf = made_leaf(top, f"SM_RD_ArchLeaf24_{tdw.mesh.get_name()}") if "candidates" not in ARGS else fit_opening(top, f"{th}.Doorway ({tdw.mesh.get_name()})")[0]
            if tleaf: FIT_MESHES.add(tleaf.mesh.get_name())
        else: tleaf = None
        q = unreal.RDPiece(); q.import_text((tleaf or old).export_text()); P[unreal.Name(f"{th}.DoorLeaf")] = q
        what[f"{th}.DoorLeaf"] = (tleaf.mesh.get_name() if tleaf else f"the old leaf (its doorway {'square' if top and not top.get('arched') else 'unmeasured'})")
    g.set_editor_property("pieces", P)
    g.set_editor_property("door_arch24", [unreal.Vector2D(u, t) for u, t in op["profile"]])
    town = bool(g.get_editor_property("town"))
    if not town and leaf: g.modify(); g.build_start_section(); what["start_section"] = "built again"
    back = g.get_editor_property("pieces").get(unreal.Name("DoorLeaf"))
    what["now"] = back.mesh.get_name() if back and back.mesh else None
    return what


def doors():
    folder(L24)
    dw, op, leaf = doors_plan()
    if leaf and PICS: picture(dw, leaf, PICS)
    each(DUNGEON_MAPS, lambda g, m: doors_map(g, m, dw, op, leaf), "doors")
    out = os.path.join(SA, "list24", "doors24.json"); os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8", newline="\n") as f: json.dump(DOORS, f, indent=1)
    REPORT.append(f"doors: {out}")


# ================================================================================================ table
BARE = "/Game/RandomDungeon/Town7/SM_Kit_PrepTableBare"


def table():
    m = unreal.load_asset(BARE)
    assert m, "962 table: no " + BARE + " (890 town makes it)"
    sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    def state():
        bs = m.get_editor_property("body_setup")
        return {"simple": sme.get_simple_collision_count(m), "convex": sme.get_convex_collision_count(m),
                "trace": str(bs.get_editor_property("collision_trace_flag")).split(".")[-1].split(":")[0] if bs else "no body setup",
                "bounds": [round(m.get_bounding_box().max.z, 1)]}
    before = state()
    bs = m.get_editor_property("body_setup")
    if bs is None:
        sme.add_simple_collisions(m, unreal.ScriptCollisionShapeType.BOX); how = "a box (no body setup)"
    elif before["simple"] == 0:
        m.modify(); bs.modify(); bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); how = "its own triangles"
    else: how = "its simple shapes as they were"
    eal.save_loaded_asset(m, only_if_is_dirty=False)
    REPORT.append(f"table: {m.get_name()} before {before}, after {state()}: {how}")

    def flag(g, mp):
        P = g.get_editor_property("pieces"); out = {}
        for k in ("PrepTable", "Town.PrepTable"):
            p = P.get(unreal.Name(k))
            if p is None: continue
            out[k] = {"mesh": p.mesh.get_name() if p.mesh else None, "collision": p.collision}
            if not p.collision and p.mesh and p.mesh.get_name() == m.get_name(): p.collision = True; P[unreal.Name(k)] = p; out[k]["set"] = True
        g.set_editor_property("pieces", P)
        return out
    each(FADE_MAPS, flag, "table")
    REPORT.append("table: nothing built again: the start sections' and the town's instances take the mesh's collision as they load")


# ================================================================================================
PARTS = {"fade": fade, "fadecheck": fadecheck, "doors": doors, "table": table}
try:
    for a in ARGS:
        if a in PARTS: PARTS[a]()
        elif a != "rebuild": REPORT.append(f"962: no part {a} ({', '.join(PARTS)})")
finally:
    for line in REPORT: print(line); unreal.log("RD962 " + line)
    REPORT = None; gc.collect()

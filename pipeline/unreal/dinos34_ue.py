"""dinos34_ue: 987 dinos (the list of 2026-12-28, PR 16; docs/improvements34_plan.md): the 138 kinds of animal of SourceArt/list34/dinos34_game.json (made by
pipeline/blender_numpy/dinos34_game.py) on brokenspire. Imported by 987_improvements34.py, not run.

    987 dinos <folder>                   <folder>: dino34.py's SK_Dino_<Kind>.fbx and T_Dino_<Kind>_A_*.png. Each kind imported in the empty rl_scratch under
                                         /Game/RandomDungeon/List34/Dinos/<Kind> (mesh, clips, pictures, material, three levels of detail made by the engine), a kind that is
                                         there and whose files have not changed skipped; then the table DinoKinds34 and the companies DinoCompanies34 on brokenspire
    987 dinos <folder> again             every kind once more;  kinds=<a>+<b>: these only (with `again`: these once more; the table keeps the others' rows)
    987 dinos <folder> import            the imports alone;  987 dinos <folder> table: the table alone (every kind must be there)

It can be stopped and started again: each kind is saved before the next begins, and it stops by itself, saying so, when the machine is short of memory (start the editor
again and run it once more). The table holds soft references: a kind is loaded as its herd comes near and let go after (C++ RD/RDList34g.cpp). Run 869 before a cook."""
import ctypes, hashlib, json, os
import unreal
import foes32_ue as F

eal = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; MP = unreal.MaterialProperty
ART = os.path.join(F.SA, "list34"); ROOT = "/Game/RandomDungeon/List34/Dinos"; TAG = "RD34_src"; LODS = 4
GB = 1 << 30


class Nones(dict):          # (F.monster asks for its clips: the table's own row has none of them, only numbers)
    def __missing__(self, k): return None


def memory():
    """(free physical, free commit) in GB"""
    class M(ctypes.Structure): _fields_ = [("n", ctypes.c_ulong), ("load", ctypes.c_ulong)] + [(k, ctypes.c_ulonglong) for k in ("tp", "ap", "tpf", "apf", "tv", "av", "aev")]
    m = M(); m.n = ctypes.sizeof(M); ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m)); return m.ap / GB, m.apf / GB


def files(k, src): return [os.path.join(src, k["fbx"])] + [os.path.join(src, k["textures"][x]) for x in ("D", "N", "ORM")]


def mark(k, src):
    h = hashlib.sha1(f"2|{LODS}|{k['tex_max']}|".encode())
    for f in files(k, src):
        assert os.path.exists(f), ("no file: run dino34.py", f)
        with open(f, "rb") as x: h.update(x.read())
    return h.hexdigest()


def paths(k): d = f"{ROOT}/{k['model']}"; return d, f"{d}/SK_Dino_{k['model']}"


def clip_path(k, c): return f"{ROOT}/{k['model']}/AS_{k['model']}_{c}"


def there(k): return eal.does_asset_exist(paths(k)[1]) and all(eal.does_asset_exist(clip_path(k, c)) for c in k["seconds"])


def wings():
    """the dragonfly's material: one slot for the whole beast, so what is a wing is told by the picture's own colour (its wings are the only pale grey in it; measured
    on the picture: 85 to 96 % of the wings' area taken, none of the body)"""
    p = f"{ROOT}/M_D34_Wings"; m = F.load(p)
    if m: return m
    U = unreal; ST = U.MaterialSamplerType; m = F.AT.create_asset("M_D34_Wings", ROOT, U.Material, U.MaterialFactoryNew()); assert m, p
    m.set_editor_property("blend_mode", U.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property("translucency_lighting_mode", U.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); m.set_editor_property("two_sided", True)
    def e(c, x, y, **q):
        n = MEL.create_material_expression(m, c, x, y)
        for a, b in q.items(): n.set_editor_property(a, b)
        return n
    def link(a, o, b, i): assert MEL.connect_material_expressions(a, o, b, i), i
    S = {}
    for i, (k, t, st) in enumerate((("D", unreal.load_asset("/Engine/EngineResources/DefaultTexture"), ST.SAMPLERTYPE_COLOR), ("N", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal"), ST.SAMPLERTYPE_NORMAL), ("ORM", F.FIRST_ORM[0], ST.SAMPLERTYPE_MASKS))):
        S[k] = e(U.MaterialExpressionTextureSampleParameter2D, -900, i * 280, parameter_name=k, texture=t, sampler_type=st)
    cu = e(U.MaterialExpressionCustom, -560, -160, code="float hi = max(C.r, max(C.g, C.b)), lo = min(C.r, min(C.g, C.b)); return saturate((0.4 - (hi - lo) / max(hi, 0.02)) * 8.0) * saturate((hi - 0.06) * 14.0);", output_type=U.CustomMaterialOutputType.CMOT_FLOAT1, description="RDWing34")
    ci = U.CustomInput(); ci.set_editor_property("input_name", "C"); cu.set_editor_property("inputs", [ci]); link(S["D"], "RGB", cu, "C")
    body = e(U.MaterialExpressionConstant, -560, 40, r=1.0); clear = e(U.MaterialExpressionScalarParameter, -560, 120, parameter_name="WingOpacity", default_value=0.3); lp = e(U.MaterialExpressionLinearInterpolate, -300, 0); link(body, "", lp, "A"); link(clear, "", lp, "B"); link(cu, "", lp, "Alpha")
    for a, o, b in ((S["D"], "RGB", MP.MP_BASE_COLOR), (S["N"], "RGB", MP.MP_NORMAL), (S["ORM"], "G", MP.MP_ROUGHNESS), (lp, "", MP.MP_OPACITY)): assert MEL.connect_material_property(a, o, b), str(b)
    MEL.set_material_usage(m, U.MaterialUsage.MATUSAGE_SKELETAL_MESH); MEL.recompile_material(m); eal.save_loaded_asset(m, False); return m


def one(k, src, again):
    """one kind imported, dressed, given its levels of detail and saved: its row of dinos34_assets.json, or None when nothing had changed"""
    dst, mp = paths(k); sha = mark(k, src)
    if there(k) and not again and str(eal.get_metadata_tag(unreal.load_asset(mp), TAG)) == sha: return None
    fresh = not there(k); px = k["textures"]["D"][:-len("_D.png")]
    mesh, seqs = F.skinned(os.path.join(src, k["fbx"]), dst, k["model"], {c: float(s) for c, s in k["seconds"].items()}, not fresh); assert mesh.get_path_name().split(".")[0] == mp, mesh.get_path_name()
    mi = F.material(px[2:], dst, src, px, again=not fresh)
    if k["way"] == "dragonfly":
        MEL.set_material_instance_parent(mi, wings())
        for x in ("D", "N", "ORM"): MEL.set_material_instance_texture_parameter_value(mi, x, F.need(f"{dst}/Tex/{px}_{x}"))
        MEL.update_material_instance(mi); eal.save_loaded_asset(mi, False)
    kb = 0
    for x in ("D", "N", "ORM"):
        t = F.need(f"{dst}/Tex/{px}_{x}"); t.set_editor_property("never_stream", False)
        if int(t.get_editor_property("max_texture_size")) != k["tex_max"]: t.set_editor_property("max_texture_size", k["tex_max"])
        eal.save_loaded_asset(t, True); s = min(k["tex_max"], int(t.blueprint_get_size_x())); kb += s * s * (4 / 3) * (0.5 if x != "N" else 1.0) / 1024; t = None
    F.dress(mesh, lambda slot: mi); sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem); assert sub.regenerate_lod(mesh, LODS), ("no levels of detail", k["model"])
    v = [int(sub.get_num_verts(mesh, i)) for i in range(LODS)]; assert all(v[i + 1] < v[i] * 0.85 for i in range(LODS - 1)) and v[-1] > 0, ("its levels of detail are not smaller", k["model"], v)
    eal.set_metadata_tag(mesh, TAG, sha); eal.save_loaded_asset(mesh, False)
    disk = sum(os.path.getsize(p) for p in (unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir() + str(a).split(".")[0][len("/Game/"):] + ".uasset") for a in eal.list_assets(dst, recursive=True)) if os.path.exists(p))
    return {"vertices": v, "textures_kb": round(kb), "clips": len(seqs), "disk_mb": round(disk / (1 << 20), 2)}


def imports(P, kinds, src, again):
    rec_p = os.path.join(ART, "dinos34_assets.json"); rec = json.load(open(rec_p, encoding="utf-8")) if os.path.exists(rec_p) else {}; F.scratch(); done = skipped = 0
    # (the wings' parent and the first M_F32 take an ORM picture as their default: the first kind's)
    for n, k in enumerate(kinds):
        phys, com = memory()
        if phys < 5.0 or com < 8.0: raise RuntimeError(f"987 dinos stopped: {phys:.1f} GB of memory and {com:.1f} GB to commit are free. {done} made, {skipped} there already, {len(kinds) - n} to go: start the editor again and run it once more")
        if k["way"] == "dragonfly" and not F.FIRST_ORM[0]: F.FIRST_ORM[0] = next((t for t in (F.load(f"{ROOT}/{q['model']}/Tex/{q['textures']['ORM'][:-4]}") for q in kinds) if t), None) or F.texture(os.path.join(src, k["textures"]["ORM"]), paths(k)[0] + "/Tex", "ORM")
        r = one(k, src, again)
        if r is None: skipped += 1
        else:
            done += 1; rec[k["model"]] = r; unreal.log(f"987 dinos: {n + 1}/{len(kinds)} {k['model']} {r}")
            with open(rec_p, "w", encoding="utf-8", newline="\n") as f: f.write("{\n" + ",\n".join(f" {json.dumps(a)}: {json.dumps(rec[a])}" for a in sorted(rec)) + "\n}\n")
        if n % 4 == 3 or r: F.obj_gc()          # (the editor's memory kept low: nothing of a kind is held past it)
    F.obj_gc(); P(f"dinos: {done} kinds imported, {skipped} there already" + (f"; {sum(rec[a]['disk_mb'] for a in rec):.0f} MB on disk" if rec else ""))


def row(k, items, P):
    """a kind's FRDDinoKind34: its FRDMonsterDef of numbers, its assets by soft reference (each loaded once here to be set, then let go)"""
    c = dict(k["clips"]); rests = c.pop("rests"); d = F.monster(dict(k, clips=c), None, Nones(), {"walk": k["walk"], "run": k["run"] or k["walk"] * 2, "hits": k["hits"]}); d.set_editor_property("attacks", []); r = unreal.RDDinoKind34(); S = r.set_editor_property; h = k["herd"]
    S("row", d); S("family", k["family"]); S("way", k["way"]); S("mesh", F.need(paths(k)[1])); clip = lambda x: F.need(clip_path(k, x))
    for u in ("idle", "walk", "run", "hit", "death", "roar", "glide", "flap", "swim", "flutter", "hover", "fly"):
        if c.get(u): S(u, clip(c[u]))
    S("attacks", [clip(a) for a in c["attacks"]]); S("rests", [clip(a) for a in rests])
    S("min_n", int(h["n"][0])); S("max_n", int(h["n"][1])); S("spread_m", float(h["spread_m"])); S("round_m", float(h["round_m"])); S("young", float(h["young"])); S("young_scale", float(h["young_scale"])); S("drink_share", float(h["drink"]))
    for u in ("passive", "hunter", "shakes"): S(u, bool(h[u]))
    S("loot", F.loot(h["loot"], items, k["name"], P)); S("water", float(k["water"])); S("woods", k["land"] in ("woods", "both")); S("open", k["land"] in ("open", "both")); S("waterline_cm", float(k["waterline"])); S("height_cm", float(k["height"])); S("span_cm", float(k["span"])); return r


def table(P, J, only):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem); assert not les.is_in_play_in_editor(), "play runs"
    miss = [k["model"] for k in J["kinds"] if (not only or k["model"] in only) and not there(k)]; assert not miss, ("not imported", miss); mp = "/Game/RandomDungeon/Maps/brokenspire"
    if ues.get_editor_world().get_path_name().split(".")[0] != mp: assert les.load_level(mp), mp
    g = unreal.GameplayStatics.get_actor_of_class(ues.get_editor_world(), unreal.RDDungeonGenerator); assert g; items = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; have = {str(x) for x in g.get_editor_property("sounds").keys()}; rows = []
    for n, k in enumerate(J["kinds"]):
        if only and k["model"] not in only: continue
        assert f"Monster.{k['sound']}.Step" in have, (k["name"], "no voice", k["sound"], "run 985 dinofoes first"); rows.append(row(k, items, P))
        if n % 10 == 9: F.obj_gc()
    # (by name, kept in the json's order: a herd's kind is an index into this table, drawn from the world's seed)
    order = [k["name"] for k in J["kinds"]]; new = {str(r.get_editor_property("row").get_editor_property("name")): r for r in rows}; old = {str(r.get_editor_property("row").get_editor_property("name")): r for r in g.get_editor_property("dino_kinds34")} if only else {}
    all_ = [new.get(n) or old.get(n) for n in order]; assert all(all_), ("kinds= needs the table laid whole once first", [n for n, r in zip(order, all_) if not r]); cs = []
    for c in J["companies"]:
        q = unreal.RDDinoCompany34(); q.set_editor_property("id", c["id"]); q.set_editor_property("place", c["place"]); q.set_editor_property("weight", float(c["weight"])); ps = []
        for p in c["parts"]:
            x = unreal.RDDinoPart34(); x.set_editor_property("families", [unreal.Name(f) for f in p["families"]]); x.set_editor_property("chance", float(p["chance"])); x.set_editor_property("share", float(p["share"])); x.set_editor_property("off_m", float(p["off_m"])); ps.append(x)
        q.set_editor_property("parts", ps); cs.append(q)
    g.modify(); g.set_editor_property("dino_kinds34", all_); g.set_editor_property("dino_companies34", cs)
    for k, v in (("dino_chance34", "chance"), ("dino_reach_m34", "reach_m")): g.set_editor_property(k, float(J["grid"][v]))
    n = len(g.get_editor_property("dino_kinds34")); assert n == len(order), n; assert les.save_current_level(); all_ = rows = new = old = None; F.obj_gc(); P(f"dinos: {n} kinds and {len(cs)} companies on brokenspire")


def run(P, args):
    """args: 987's own arguments after "dinos": the folder, then again / import / table / kinds=<a>+<b>"""
    assert args, "987 dinos <folder of dino34.py's files> [again] [import|table] [kinds=<a>+<b>]"; src = args[0]; opt = set(args[1:]); J = json.load(open(os.path.join(ART, "dinos34_game.json"), encoding="utf-8"))
    only = next((set(a[len("kinds="):].split("+")) for a in opt if a.startswith("kinds=")), None); bad = [a for a in opt if a not in ("again", "import", "table") and not a.startswith("kinds=")]; assert not bad, ("what is", bad)
    ks = [k for k in J["kinds"] if not only or k["model"] in only]; assert ks and (not only or len(ks) == len(only)), ("no such kind", sorted(only - {k["model"] for k in ks}) if only else "")
    if "table" not in opt: assert os.path.isdir(src), ("no folder", src); imports(P, ks, src, "again" in opt)
    if "import" not in opt: table(P, J, only)

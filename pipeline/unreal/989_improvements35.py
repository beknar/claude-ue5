"""989: the user's list of 2026-12-31 (docs/improvements35.txt, its plan docs/improvements35_plan.md), in the editor (ue_exec).
  989_improvements35.py <part>[,<part>] [map=<map>[+<map>]] [icons=<dir>]
    poisons   the Rogue's poisons (SourceArt/list35/poisons35.json): a vial a grade, its recipe at the alchemist's table, who uses them
    traps     the Rogue's traps (SourceArt/list35/traps35.json): a trap a grade, its recipe at the anvil
    forge     the Warrior's works at the forge, tiers 2 to 5 and every quality after (SourceArt/list35/forge35.json)
    wraps     the Martial Artist's five sets, their materials and recipes, in each quality (SourceArt/list35/wraps35.json)
    spells    the later spells' strength against groups (SourceArt/list35/spells35.json)
    icons     the pictures of them all (icons=<dir>: rdm4_ui_cut.py --export's folder; SourceArt/list35/art35.json)
    floors    Hallowed Depths' two crypt slabs (Vel Morrath's floors): one box of collision each, and the second laid at the first's scale: its saved bounds said 6 x 6 m where it is 4 x 4, so 891 had laid it
              2 x 2 m in its 3 x 3 m place, a hole she fell through (868 floor35)
Each part writes its own things on every map of its json, taking an earlier run's out first. Run them last: after 910, 905, 918, 979, 935, 945, 988.
"""
import gc
import json
import os
import sys

import unreal

SA = r"E:\code\claude-ue5\claude_ue5\SourceArt"
L35 = os.path.join(SA, "list35")
MAPS = "/Game/RandomDungeon/Maps/"
eal = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
PARTS = [p for p in (sys.argv[1] if len(sys.argv) > 1 else "").split(",") if p]
OPT = dict(a.split("=", 1) for a in sys.argv[2:] if "=" in a)
ONLY = [m for m in OPT.get("map", "").split("+") if m]
REPORT = []
V = unreal.Vector


def read(name): return json.load(open(os.path.join(L35, name), encoding="utf-8"))


def each(fns, maps):
    """every part's work on each map, the map saved once"""
    for m in maps:
        if ONLY and m not in ONLY: continue
        if not eal.does_asset_exist(MAPS + m): REPORT.append(f"{m}: no such map"); continue
        les.load_level(MAPS + m, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        g = next((a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator)), None)
        if g is None: REPORT.append(f"{m}: no generator"); continue
        for label, fn in fns: REPORT.append(f"{label} {m}: {fn(g)}")
        g.modify(); les.save_current_level()
        g = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")


# ---------------------------------------------------------------- what a family's line of the json says at a grade
def at(F, key, g, other=0.0):
    v = F.get(key, other)
    return v[g - F["grades"][0]] if isinstance(v, list) else v


def poison_struct(F, g):
    p = unreal.RDPoison35()
    for fld, key, other in (("hits", "hits", 8), ("now", "now", 0.0), ("over", "over", 0.0), ("stack", "stack", 1), ("seconds", "seconds", 6.0), ("slow", "slow", 0.0), ("weaken", "weaken", 0.0),
                            ("expose", "expose", 0.0), ("confuse", "confuse", 0.0), ("sleep", "sleep", 0.0), ("wake_mul", "wake", 2.0), ("paralyse", "paralyse", 0.0)):
        v = at(F, key, g, other); p.set_editor_property(fld, int(v) if fld in ("hits", "stack") else float(v))
    return p


def graded(J, F): return [(g, f"{F['name']} {J['roman'][g - 1]}") for g in range(F["grades"][0], F["grades"][1] + 1)]


def recipe(J, F, g, name, have, station=None):
    rc = unreal.RDRecipe(); rc.set_editor_property("item", unreal.Name(name)); rc.set_editor_property("tier", g); rc.set_editor_property("makes34", int(J["makes"]))
    if station: rc.set_editor_property("station", unreal.Name(station))
    ps = []
    for label, any_of, n in F["parts"]:
        if any_of == "@essence": names = [J["essence"][g - 1]]; label = names[0].lower()
        elif any_of == "@metal": names = list(J["metal"][g - 1])
        else: names = list(any_of)
        here = [x for x in names if x in have]          # (a map without the wilds' herbs: the dungeon's things alone)
        assert here, ("989: nothing of this part is on the map", name, label, names)
        pt = unreal.RDRecipePart(); pt.set_editor_property("label", label); pt.set_editor_property("any_of", [unreal.Name(a) for a in here]); pt.set_editor_property("count", int(n)); ps.append(pt)
    rc.set_editor_property("parts", ps); return rc


def things(g, J, kind, fill, fallback_icon):
    """the json's items and recipes onto generator g; fill(item, family, grade) sets what it does"""
    mine = {n for F in J["families"] for _, n in graded(J, F)}
    its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in mine and i.get_editor_property("kind") != kind]
    have = {str(i.get_editor_property("name")): i for i in its}; art = {str(k) for k in g.get_editor_property("ui_art").keys()}
    other = have[fallback_icon].get_editor_property("icon") if fallback_icon in have else unreal.Name("None")
    rs = [r for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) not in mine and str(r.get_editor_property("item")) in have]
    for F in J["families"]:
        for gr, n in graded(J, F):
            d = unreal.RDItemDef()
            for fld, v in (("name", n), ("kind", kind), ("amount", 0.0), ("weight", 0.0), ("tiers", [gr]), ("looks", F["looks"]), ("icon", unreal.Name(F["icon"]) if F["icon"] in art else other),
                           ("family35", unreal.Name(F["name"])), ("grade35", gr)):
                d.set_editor_property(fld, v)
            fill(d, F, gr); its.append(d); rs.append(recipe(J, F, gr, n, have))
    g.set_editor_property("items", its); g.set_editor_property("recipes", rs)
    got = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; made = {str(r.get_editor_property("item")) for r in g.get_editor_property("recipes")}
    assert mine <= got and mine <= made, ("989: read back", sorted(mine - got), sorted(mine - made))
    return f"{len(mine)} of {len(J['families'])} families, {len(its)} items and {len(rs)} recipes on the map"


# ---------------------------------------------------------------- poisons
def poisons(g):
    J = read("poisons35.json")
    def fill(d, F, gr): d.set_editor_property("poison35", poison_struct(F, gr))
    g.set_editor_property("poison_heroes35", [unreal.Name(h) for h in J["heroes"]])
    return things(g, J, unreal.RDItemKind.POISON35, fill, "Venom Sac")


# ---------------------------------------------------------------- traps
FX = {"@dust": "/Game/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_01", "@cloud": "/Game/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_PoisonDart01"}


def asset(path):
    a = unreal.load_asset(FX.get(path, path)); assert a, ("989: no asset", path); return a


def fitted(spec):
    """(mesh, transform): [asset, longest side in cm, (roll, pitch, yaw), flatten]: its middle over the trap, its underside on the floor"""
    m = asset(spec[0]); b = m.get_bounding_box(); size = float(spec[1]); r = spec[2] if len(spec) > 2 else [0, 0, 0]; flat = float(spec[3]) if len(spec) > 3 else 1.0
    k = size / max(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z, 1.0)
    rot = unreal.Rotator(roll=r[0], pitch=r[1], yaw=r[2]); sc = V(k, k, k * flat)
    t = unreal.Transform(V(0, 0, 0), rot, sc); cs = [unreal.MathLibrary.transform_location(t, V(x, y, z)) for x in (b.min.x, b.max.x) for y in (b.min.y, b.max.y) for z in (b.min.z, b.max.z)]
    lo = [min(getattr(c, a) for c in cs) for a in "xyz"]; hi = [max(getattr(c, a) for c in cs) for a in "xyz"]
    return m, unreal.Transform(V(-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2] + 0.5), rot, sc)


def traps(g):
    J = read("traps35.json"); T = unreal.RDDamageType
    def fill(d, F, gr):
        t = unreal.RDTrap35()
        for fld, key, other in (("radius", "radius", 200.0), ("now", "now", 0.0), ("delay", "delay", 0.0), ("stun", "stun", 0.0), ("hold", "hold", 0.0), ("burn", "burn", 0.0), ("ground", "ground", 0.0), ("mist", "mist", 0.0),
                                ("push", "push", 0.0), ("wall", "wall", 0.0), ("wall_stun", "wall_stun", 0.0), ("lost", "lost", 0.0)):
            t.set_editor_property(fld, float(at(F, key, gr, other)))
        t.set_editor_property("type", getattr(T, F["type"])); t.set_editor_property("hold_all", bool(F.get("hold_all"))); t.set_editor_property("displace", bool(F.get("displace")))
        if F.get("own"): t.set_editor_property("own", poison_struct(dict(F["own"], grades=F["grades"]), gr))
        m, xf = fitted(F["mesh"]); t.set_editor_property("mesh", m); t.set_editor_property("mesh_at", xf)
        if F.get("drop"): m, xf = fitted(F["drop"]); t.set_editor_property("drop", m); t.set_editor_property("drop_at", xf)
        for key, fld in (("trigger", "trigger_fx"), ("hit", "hit_fx"), ("groundfx", "ground_fx"), ("mistfx", "mist_fx")):
            if F.get(key): t.set_editor_property(fld, asset(F[key][0])); t.set_editor_property(fld + "_scale", float(F[key][1]))
        d.set_editor_property("trap35", t)
    return things(g, J, unreal.RDItemKind.TRAP35, fill, "Iron Ingot")


# ---------------------------------------------------------------- the forge, the wraps: copies of things found, in 910's qualities
T25 = json.load(open(os.path.join(SA, "balance", "tier25.json"), encoding="utf-8")); QUAL = [""] + [q + " " for q in T25["qualities"]]
WTP = json.load(open(os.path.join(SA, "mistward", "balance6.json"), encoding="utf-8"))["weapon_tier_power"]
IK = unreal.RDItemKind


def tier_power(t): return WTP[t - 1] if t <= 5 else WTP[4] * T25["power_growth"] ** (t - 5)


def copy_struct(cls, s):
    x = cls(); x.import_text(s.export_text()); return x


def parts_recipe(name, tier, station, parts, have):
    rc = unreal.RDRecipe(); rc.set_editor_property("item", unreal.Name(name)); rc.set_editor_property("tier", tier); rc.set_editor_property("station", unreal.Name(station)); ps = []
    for label, names, n in parts:
        here = [x for x in names if x in have]; assert here, ("989: nothing of this part is on the map", name, label, names)
        pt = unreal.RDRecipePart(); pt.set_editor_property("label", label); pt.set_editor_property("any_of", [unreal.Name(a) for a in here]); pt.set_editor_property("count", int(n)); ps.append(pt)
    rc.set_editor_property("parts", ps); return rc


def without(g, makes):
    """the map's items and recipes less an earlier run's (and 910's copies of them, which carry the mark)"""
    its = list(g.get_editor_property("items")); gone = {str(i.get_editor_property("name")) for i in its if str(i.get_editor_property("make35")) in makes}
    return [i for i in its if str(i.get_editor_property("name")) not in gone], [r for r in g.get_editor_property("recipes") if str(r.get_editor_property("item")) not in gone], gone


WORKS = []


def forge(g):
    WORKS.clear()
    J = read("forge35.json"); its, rs, _ = without(g, ("Forged",)); have = {str(i.get_editor_property("name")) for i in its}; B = J["better"]; K = {IK.WEAPON: "weapon", IK.SHIELD: "shield", IK.ARMOUR: "armour"}
    own = {str(n) for n in g.get_editor_property("cave_items16")} | {str(n) for n in g.get_editor_property("things32")}; bds = list(g.get_editor_property("breakdowns")); pool = {t: {k: [] for k in K.values()} for t in range(1, 6)}
    for i in its:
        kd = i.get_editor_property("kind"); ts = list(i.get_editor_property("tiers")); nm = str(i.get_editor_property("name"))
        if kd not in K or not ts or min(ts) > 5 or max(ts) > 5 or i.get_editor_property("weight") <= 0 or nm in own or i.get_editor_property("bunker34") or i.get_editor_property("gun34"): continue
        fits = i.get_editor_property("fits") if kd == IK.ARMOUR else i.get_editor_property("weapon_fits")
        if not any(str(f.get_editor_property("hero")) == "Warrior" for f in fits): continue
        ty = str(i.get_editor_property("weapon_type")).lower()
        if ty in J["skip_types"]: continue
        bd = next((b for b in bds if ty in [str(x).lower() for x in b.get_editor_property("types")]), None)
        if not bd: continue
        rank = max([f.get_editor_property("weapon").get_editor_property("damage_rating") for f in fits] or [0]) if kd == IK.WEAPON else i.get_editor_property("amount")
        pool[min(ts)][K[kd]].append((rank, nm, i, bd, ty))          # (once, at its lowest tier: a name is one thing)
    # (a tier with few found things of a kind: the best of each type of the tier before, forged again at this tier's strength)
    again = {(t, kd): [] for t in range(1, 6) for kd in K.values()}
    for t in range(2, 6):
        for kd, n in J["most"].items():
            seen = {e[4] for e in pool[t][kd]}; more = [e for e in sorted(pool[t - 1][kd], key=lambda e: (-e[0], e[1])) if kd == "weapon" and not (e[4] in seen or seen.add(e[4]))]
            again[t, kd] = more[:max(0, n - len(pool[t][kd]))]
    out = []; n_q = 0; lines = []
    for t in range(1, 6):
        for kd, L in pool[t].items():
            old = {e[1] for e in again[t, kd]}; L = L + again[t, kd]
            # (the best of each type first, then the rest by rank)
            L.sort(key=lambda e: (-e[0], e[1])); seen = set(); first = [e for e in L if not (e[4] in seen or seen.add(e[4]))]; L = first + [e for e in L if e not in first]
            for q, qn in enumerate(QUAL):
                if q == 0 and t == 1: continue          # (tier 1's are the found ones themselves: 914)
                gt = t + 5 * q
                for rank, nm, i, bd, ty in L[:J["most" if q == 0 else "deep_most"][kd]]:
                    c = copy_struct(unreal.RDItemDef, i); nn = f"{qn}{'Master-Forged' if nm in old else 'Forged'} {nm}"; dur = (1.0 + T25["quality_durability_step"] * q) * B["durability"]
                    for fld, v in (("name", nn), ("tiers", [gt]), ("weight", 0.0), ("make35", unreal.Name("Forged")), ("durability", i.get_editor_property("durability") * dur), ("looks", "forged by her own hand  ·  " + str(i.get_editor_property("looks")))): c.set_editor_property(fld, v)
                    if kd == "armour": c.set_editor_property("fits", [f for f in c.get_editor_property("fits") if str(f.get_editor_property("hero")) == "Warrior"])
                    else:
                        fits = []
                        for wf in c.get_editor_property("weapon_fits"):
                            if str(wf.get_editor_property("hero")) != "Warrior": continue
                            w = wf.get_editor_property("weapon"); w.set_editor_property("name", nn); w.set_editor_property("item", nn)
                            if w.get_editor_property("durability") > 0: w.set_editor_property("durability", w.get_editor_property("durability") * dur)
                            if kd == "weapon": w.set_editor_property("damage", float(round((8 + 3 * w.get_editor_property("damage_rating")) * tier_power(gt) * B["damage"])))
                            wf.set_editor_property("weapon", w); fits.append(wf)
                        c.set_editor_property("weapon_fits", fits)
                    if kd == "weapon": c.set_editor_property("amount", i.get_editor_property("amount") * dur)
                    else: c.set_editor_property("amount", min(i.get_editor_property("amount") + T25["quality_armour_step"] * q + B["armour"], B["armour_most"]))
                    f_ = J["cost"][t - 1] * (1 + J["quality_cost"] * q)
                    ps = [(str(gv).lower(), [str(gv)], max(1, round(n * f_))) for gv, n in zip(bd.get_editor_property("gives"), bd.get_editor_property("per_tier"))]
                    ps.append((J["essence"][t - 1].lower(), [J["essence"][t - 1]], J["essence_count"][t - 1])); rs.append(parts_recipe(nn, gt, "Forge", ps, have)); out.append(c); n_q += q > 0
                    if q == 0: lines.append(f"{t}:{nm}"); WORKS.append({"tier": t, "name": nn, "like": nm, "kind": kd, "damage_or_armour": round(max([w.get_editor_property("weapon").get_editor_property("damage") for w in c.get_editor_property("weapon_fits")] or [0]) if kd == "weapon" else c.get_editor_property("amount"), 3), "durability": round(c.get_editor_property("amount") if kd == "weapon" else c.get_editor_property("durability"))})
    if g.get_world().get_name() == "mistward_castle": json.dump({"_note": "written by 989 forge on mistward_castle: read by blender_numpy/crafts35_doc.py", "works": WORKS}, open(os.path.join(SA, "list35", "forge35_works.json"), "w", encoding="utf-8", newline="\n"), indent=1, ensure_ascii=False)
    # (a worked set resists as its like does: by its type's words alone plate became leather)
    ak = g.get_editor_property("armour_kinds29"); ak = {str(k): str(v) for k, v in ak.items()} if ak else {}
    for k in [k for k in ak if "Forged " in k]: ak.pop(k)
    for c in out:
        nn = str(c.get_editor_property("name")); nm = nn.split("Forged ", 1)[1]
        if c.get_editor_property("kind") == IK.ARMOUR and nm in ak: ak[nn] = ak[nm]
    if ak: g.set_editor_property("armour_kinds29", {unreal.Name(k): unreal.Name(v) for k, v in ak.items()})
    g.set_editor_property("items", its + out); g.set_editor_property("recipes", rs); return f"{len(out)} works ({n_q} of them in a quality): " + ", ".join(lines)


def cloths():
    """the wraps' five materials: one of our own (a tint over a weave), an instance a set"""
    MEL = unreal.MaterialEditingLibrary; D = "/Game/RandomDungeon/List35"; J = read("wraps35.json"); at_ = unreal.AssetToolsHelpers.get_asset_tools(); mp = D + "/M_List35_Cloth"
    if not eal.does_asset_exist(mp):
        m = at_.create_asset("M_List35_Cloth", D, unreal.Material, unreal.MaterialFactoryNew()); m.set_editor_property("used_with_skeletal_mesh", True); new = lambda c, x, y: MEL.create_material_expression(m, c, x, y)
        tc = new(unreal.MaterialExpressionTextureCoordinate, -1100, 0); ti = new(unreal.MaterialExpressionScalarParameter, -1100, 150); ti.set_editor_property("parameter_name", "Tile"); ti.set_editor_property("default_value", 14.0)
        uv = new(unreal.MaterialExpressionMultiply, -900, 50); MEL.connect_material_expressions(tc, "", uv, "A"); MEL.connect_material_expressions(ti, "", uv, "B")
        nt = new(unreal.MaterialExpressionTextureSample, -700, 50); nt.set_editor_property("texture", unreal.load_asset("/Game/Cyberpunk/Textures/Tileable/Fabric/T_Fabric_A_Normal")); nt.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL); MEL.connect_material_expressions(uv, "", nt, "UVs")
        tn = new(unreal.MaterialExpressionVectorParameter, -700, 350); tn.set_editor_property("parameter_name", "Tint"); tn.set_editor_property("default_value", unreal.LinearColor(0.5, 0.45, 0.35, 1))
        # (the weave darkens where its normal leans: the cloth reads as cloth from her camera)
        pw = new(unreal.MaterialExpressionPower, -450, 200); pw.set_editor_property("const_exponent", 3.0); MEL.connect_material_expressions(nt, "B", pw, "Base")
        bc = new(unreal.MaterialExpressionMultiply, -250, 250); MEL.connect_material_expressions(pw, "", bc, "A"); MEL.connect_material_expressions(tn, "", bc, "B")
        ro = new(unreal.MaterialExpressionScalarParameter, -250, 450); ro.set_editor_property("parameter_name", "Rough"); ro.set_editor_property("default_value", 0.8); me = new(unreal.MaterialExpressionScalarParameter, -250, 550); me.set_editor_property("parameter_name", "Metal")
        P = unreal.MaterialProperty
        for e, o, k in ((bc, "", P.MP_BASE_COLOR), (nt, "RGB", P.MP_NORMAL), (ro, "", P.MP_ROUGHNESS), (me, "", P.MP_METALLIC)): assert MEL.connect_material_property(e, o, k), ("989: not connected", str(k))
        MEL.recompile_material(m); eal.save_loaded_asset(m, False)
    base = unreal.load_asset(mp); out = {}
    for s in J["sets"]:
        n = "MI_L35_" + "".join(c for c in s["name"] if c.isalnum()); p = f"{D}/{n}"; mi = unreal.load_asset(p) if eal.does_asset_exist(p) else at_.create_asset(n, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, base); c = s["cloth"]; MEL.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(*c["tint"], 1))
        for k, v in (("Rough", c["rough"]), ("Metal", c["metal"]), ("Tile", c["tile"])): MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
        eal.save_loaded_asset(mi, False); out[s["name"]] = mi
    return out


def trimmed(src, name, cut):
    """her copy of a set's mesh without the parts ('cut') that lie wholly within a band of heights of her rest pose; made anew each run, in place"""
    AU = unreal.GeometryScript_AssetUtils; path = f"/Game/JRPG/HeroArmour/MartialArtist/Wraps35/SK_MA_Wraps35_{''.join(ch for ch in name if ch.isalnum())}"
    d = unreal.DynamicMesh(); AU.copy_mesh_from_skeletal_mesh(src, d, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    Q = unreal.GeometryScript_MeshQueries; L = unreal.GeometryScript_List; tl = lambda r: next(x for x in (r if isinstance(r, tuple) else (r,)) if isinstance(x, (unreal.GeometryScriptTriangleList, unreal.GeometryScriptVectorList)))
    tri = [(int(t.x), int(t.y), int(t.z)) for t in L.convert_triangle_list_to_array(tl(Q.get_all_triangle_indices(d, True)))]; z = [v.z for v in L.convert_vector_list_to_array(tl(Q.get_all_vertex_positions(d, False)))]
    up = list(range(len(z)))
    def root(a):
        while up[a] != a: up[a] = up[up[a]]; a = up[a]
        return a
    for a, b, c in tri: up[root(a)] = root(b); up[root(c)] = root(b)
    lo, hi = {}, {}
    for a in {v for t in tri for v in t}: r = root(a); lo[r] = min(lo.get(r, 1e9), z[a]); hi[r] = max(hi.get(r, -1e9), z[a])
    off = {r for r in lo if any(lo[r] >= a and hi[r] <= b for a, b in cut)}; ids = [i for i, t in enumerate(tri) if root(t[0]) in off]; assert 0 < len(ids) < len(tri), ("989: nothing or all of it cut", name, len(ids), len(tri))
    unreal.GeometryScript_MeshEdits.delete_triangles_from_mesh(d, L.convert_array_to_index_list(ids, unreal.GeometryScriptIndexType.TRIANGLE))
    m = unreal.load_asset(path) or unreal.EditorAssetLibrary.duplicate_asset(src.get_path_name().split(".")[0], path); o = unreal.GeometryScriptCopyMeshToAssetOptions(); o.set_editor_property("enable_recompute_normals", False); o.set_editor_property("enable_recompute_tangents", True)
    AU.copy_mesh_to_skeletal_mesh(d, m, o, unreal.GeometryScriptMeshWriteLOD()); unreal.EditorAssetLibrary.save_loaded_asset(m, False); REPORT.append(f"wraps: {name}: {len(off)} of {len(lo)} parts left off, {len(ids)} of {len(tri)} triangles"); return m


def wraps_fn():
    J = read("wraps35.json"); mats = cloths(); cuts = {}
    def fn(g):
        its, rs, gone = without(g, ("Wraps", "WrapMat")); by = {str(i.get_editor_property("name")): i for i in its}; art = {str(k) for k in g.get_editor_property("ui_art").keys()}; looks = g.get_editor_property("weapon_looks16"); perks = g.get_editor_property("armour_perks16")
        for k in [k for k in looks.keys() if str(k) in gone]: looks.pop(k)
        for k in [k for k in perks.keys() if str(k) in gone]: perks.pop(k)
        leather = by["Light Leather"]; out = []; nq = len(QUAL)
        for t, m in enumerate(J["materials"], 1):
            c = copy_struct(unreal.RDItemDef, leather)
            for fld, v in (("name", m["name"]), ("weight", 0.0), ("tiers", [t + 5 * q for q in range(nq)]), ("looks", m["looks"]), ("found_max", 2), ("make35", unreal.Name("WrapMat"))): c.set_editor_property(fld, v)
            if m["icon"] in art: c.set_editor_property("icon", unreal.Name(m["icon"]))
            out.append(c); by[m["name"]] = c
        for t, s in enumerate(J["sets"], 1):
            like = by.get(s["like"]); assert like, ("989: no such armour", s["like"]); fits = [f for f in like.get_editor_property("fits") if str(f.get_editor_property("hero")) == J["hero"]]; assert fits and len(fits[0].get_editor_property("meshes")), ("989: no fit for her", s["like"])
            if s.get("cut"):
                ms = list(fits[0].get_editor_property("meshes")); assert len(ms) == 1; cuts[s["name"]] = cuts.get(s["name"]) or trimmed(ms[0], s["name"], s["cut"]); f = copy_struct(type(fits[0]), fits[0]); f.set_editor_property("meshes", [cuts[s["name"]]]); fits = [f]
            for q, qn in enumerate(QUAL):
                c = copy_struct(unreal.RDItemDef, like); nn = qn + s["name"]
                for fld, v in (("name", nn), ("weight", 0.0), ("tiers", [t + 5 * q]), ("fits", fits), ("looks", s["looks"]), ("slower", 0.0), ("speed_rating", 10), ("damage_rating", min(10, round(s["armour"] * 20))), ("make35", unreal.Name("Wraps")),
                               ("amount", min(s["armour"] + T25["quality_armour_step"] * q, T25["quality_armour_max"])), ("durability", s["durability"] * (1 + T25["quality_durability_step"] * q)), ("armour_weight", unreal.RDArmourWeight.LIGHT)): c.set_editor_property(fld, v)
                if s["icon"] in art: c.set_editor_property("icon", unreal.Name(s["icon"]))
                e = unreal.RDArmourPerk16(); e.set_editor_property("evade35", s["evade"] + J["evade_step"] * q); e.set_editor_property("mana35", s["chi"] + J["chi_step"] * q); perks[unreal.Name(nn)] = e; looks[unreal.Name(nn)] = mats[s["name"]]
                n = J["count"][t - 1] + J["quality_cost"] * q; m = J["materials"][t - 1]["name"]
                rs.append(parts_recipe(nn, t + 5 * q, "None", [(m.lower(), [m], n), (J["essence"][t - 1].lower(), [J["essence"][t - 1]], 1 + q)] + [tuple(w) for w in s["with"]], by)); out.append(c)
        g.set_editor_property("items", its + out); g.set_editor_property("recipes", rs); g.set_editor_property("weapon_looks16", looks); g.set_editor_property("armour_perks16", perks)
        return f"{len(out) - len(J['materials'])} sets and {len(J['materials'])} materials"
    return fn


_L11 = {}
def looks11():
    # (the list of 2026-11-11's looks of Starfall, Singularity and Soul Rend: 910 makes the first two again from Meteor Storm and Void Rift, and
    # 868 spells11 had failed since somebody ran it without 918 after it)
    if not _L11:
        with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "balance", "list11_spells.json"), encoding="utf-8") as f: J = json.load(f)
        want = {n for lk in J["looks"].values() for n in (lk.get(k) for k in ("cast", "bolt", "impact", "area")) if n}; ar = unreal.AssetRegistryHelpers.get_asset_registry(); at = {}
        for a in sorted(str(a.package_name) for pk in ("MagicProjectilesVol5", "MagicProjectilesVol4", "VortexNiagaraFX", "AbsorbtionFX", "Aura", "AbstractFX", "EnergySourceFX", "ShockWaves", "WeaponSlashFX") for a in ar.get_assets_by_path("/Game/" + pk, recursive=True) if str(a.asset_name) in want): at.setdefault(a.rsplit("/", 1)[1], a)
        assert want <= set(at), ("989: no such system", want - set(at)); _L11.update({n: {**lk, **{k: unreal.load_asset(at[lk[k]]) for k in ("cast", "bolt", "impact", "area") if lk.get(k)}} for n, lk in J["looks"].items()})
    return _L11
def look11(s, lk):
    for k in ("cast", "bolt", "impact", "area"):
        if k in lk: s.set_editor_property(k + "_fx", lk[k])
        s.set_editor_property(k + "_fx_scale", 1.0)
    if "area_every" in lk: s.set_editor_property("area_every", float(lk["area_every"]))
    s.set_editor_property("use_colors", bool(lk.get("colors", False)))
    if "light" in lk: v = lk["light"]; s.set_editor_property("light_color", unreal.LinearColor(v[0], v[1], v[2], 1.0)); s.set_editor_property("light_intensity", float(v[3]))


def spells(g):
    J = read("spells35.json"); sp = list(g.get_editor_property("spells")); n = []
    for s in sp:
        nm = str(s.get_editor_property("name")); s.set_editor_property("group35", float(J["group"].get(nm, 0.0))); s.set_editor_property("near35", float(J["near"].get(nm, 0.0))); s.set_editor_property("leaps35", J["leaps"].get(nm, 0)); n += [nm] if nm in J["group"] else []
        for k, v in J["set"].get(nm, {}).items(): s.set_editor_property(k, v)
        if nm in looks11(): look11(s, looks11()[nm])
    g.set_editor_property("spells", sp); return f"{len(n)} of {len(J['group'])} spells; not on the map: {sorted(set(J['group']) - set(n))}"


# ---------------------------------------------------------------- their pictures
def icons_fn():
    folder = OPT.get("icons", ""); assert os.path.isdir(folder), ("989 icons: icons=<the folder of rdm4_ui_cut.py --export>", folder)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from ui_tex import ui_texture
    A = read("art35.json"); keys = sorted({e["name"] for e in A["elements"]})
    tex = {k: ui_texture(os.path.join(folder, f"{k}.png"), "/Game/RandomDungeon/UI", f"T_RDM4_{k}") for k in keys if os.path.exists(os.path.join(folder, f"{k}.png"))}
    REPORT.append(f"icons: {len(tex)} of {len(keys)} pictures; without: {[k for k in keys if k not in tex]}")
    fam = {F["name"]: F["icon"] for f in ("poisons35.json", "traps35.json") for F in read(f)["families"]}; W = read("wraps35.json"); named = {q + e["name"]: e["icon"] for e in W["sets"] + W["materials"] for q in QUAL}
    def fn(g):
        ua = g.get_editor_property("ui_art"); n = 0
        for k, t in tex.items():
            a = unreal.RDUIArt(); a.set_editor_property("texture", t); a.set_editor_property("border", unreal.Vector4(0, 0, 0, 0)); a.set_editor_property("inner", unreal.Vector4(0, 0, 1, 1)); ua[unreal.Name(k)] = a
        g.set_editor_property("ui_art", ua); its = list(g.get_editor_property("items"))
        for i in its:
            k = fam.get(str(i.get_editor_property("family35"))) or named.get(str(i.get_editor_property("name")))
            if k in tex: i.set_editor_property("icon", unreal.Name(k)); n += 1
        g.set_editor_property("items", its); return f"{n} items given theirs"
    return fn


# ---------------------------------------------------------------- the crypt's floors
def floors():
    sme = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for n in ("SM_Floor_Crypt_Var_01", "SM_Floor_Crypt_Var_02"):
        m = unreal.load_asset("/Game/HallowedDepths/Meshes/Modules/" + n); assert m, n
        a = sme.get_convex_collision_count(m), sme.get_simple_collision_count(m); sme.remove_collisions(m); sme.add_simple_collisions(m, unreal.ScriptCollisionShapeType.BOX)
        b = m.get_bounding_box(); e = list(m.get_editor_property("body_setup").get_editor_property("agg_geom").get_editor_property("box_elems")); assert len(e) == 1, (n, len(e))
        size = [e[0].get_editor_property(k) for k in "xyz"]; drawn = [b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z]; assert all(abs(x - y) < 1.0 for x, y in zip(size, drawn)), (n, size, drawn)
        vs = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, 0)[0]; assert abs(max(v.x for v in vs) - b.max.x) < 2 and abs(min(v.y for v in vs) - b.min.y) < 2, (n, "its bounds are not its vertices'")
        assert eal.save_loaded_asset(m, False); REPORT.append(f"floors: {n}: convex, simple {a} -> one box of {[round(x) for x in size]}")


def crypt(g):
    ps = g.get_editor_property("pieces"); one = ps[unreal.Name("Crypt.Floor_Stone")]; two = unreal.load_asset("/Game/HallowedDepths/Meshes/Modules/SM_Floor_Crypt_Var_02"); n = 0
    for k in [str(k) for k in ps.keys()]:
        if k.startswith("Crypt.Floor_") and k.endswith("_Alt"): p = unreal.RDPiece(); assert p.import_text(one.export_text()); p.set_editor_property("mesh", two); ps[unreal.Name(k)] = p; n += 1
    g.set_editor_property("pieces", ps); return f"{n} pieces at the first slab's scale"


if "floors" in PARTS: floors(); PARTS.remove("floors"); each([("floors", crypt)], ["vel_morrath"])
WORK = {"poisons": lambda: poisons, "traps": lambda: traps, "forge": lambda: forge, "wraps": wraps_fn, "spells": lambda: spells, "icons": icons_fn}
assert all(p in WORK for p in PARTS), ("989: parts", sorted(WORK), "asked", PARTS)
if PARTS: each([(p, WORK[p]()) for p in PARTS], read("poisons35.json")["maps"])
for r in REPORT: print("989", r)
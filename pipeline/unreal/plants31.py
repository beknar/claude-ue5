"""The list of 2026-12-24, PR 3: the volcanic biomes' plants, run by 983_improvements31.py (its parts plants and plants_off):

    part_plants(g, report)       on brokenspire's generator g:
        graphs  the material of every low plant and tree of the volcanic biomes read as text (wpo_judge31.py): whether its world position
                offset is held at the plant's foot. The bases that are not go into the generator's WildBobBases31 (rd.Clump31: their plants
                drawn without the offset), and what was read of each into SourceArt/list31/plants31.json ("graphs").
        feet    each low plant's and tree's outline at its foot, read off its mesh, on its entry (Foot31, bClump31): held to the drawn ground.
        trees   every dead or burned tree whose material moves given a copy of it (/Game/RandomDungeon/List31/Trees, never the pack's own),
                whose offset is a lerp by MPC_RD_Wind's DeadTrees31 (rd.DeadTrees31) from the pack's sway to DEAD_HLSL's: speed, phase,
                bearing, strength, moving and resting time by the tree's own place. RDList31b.cpp's RDL31bTreeAt is the same rule in C++: change
                both together. The copies join WildWindMats28 (the offset off past 80 m, rigid shadows).
        What the entries held before is in plants31.json ("entries"), written before anything changes.
    part_plants_off(g, report)   the entries, the lists and the wind's set put back; the copies stay on the disk, used by nothing

Order: 978 burned, 977 wind, 977 blend, 981 sway, then this, then 944 nanite_wild and 869; again after any stage that writes the biomes anew.
Before 977 wind or 977 blend is run again: plants_off, then those, then this (they would copy our trees' copies)."""
import gc, importlib, json, os, re, sys, tempfile, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wpo_judge31
importlib.reload(wpo_judge31)          # (ue_exec keeps a module imported between runs)
try: import unreal
except ImportError: unreal = None      # (python plants31.py: the rule's numbers checked outside the editor)

BIOMES = ("volcanoes", "volcanic tundra", "geothermal caldera")
LOW = ("grass", "flower", "bush", "reed", "log")
FLAT = re.compile(r"pebble|rock|snow_?pile", re.I)                      # (stones laid as grass: a flat scatter, its outline no plant's foot)
DEAD = re.compile(r"burn_?tree|burnt|dead|charred|^SM_Tree02$", re.I)    # (VolcanoLand's SM_Tree02 is its bare tree)
HERE = "/Game/RandomDungeon/List31/Trees"
MPC = "/Game/RandomDungeon/Wild/MPC_RD_Wind"
SCALAR = "DeadTrees31"
DESC = "DeadTree31"
BEND_CM, REF_H_CM, TWIG_CM, BOUND_CM = 34.0, 800.0, 1.6, 200.0

# W the vertex from the tree's pivot in the world's axes, O the tree's place, T the time, S the wind's strength, K the wilds' sway (rd.WildWind28), R the
# height at which Bend is reached (named R so that 981's sway30, which updates a Custom node's code, finds its input there), Twig the flutter
DEAD_HLSL = r"""int2 q = (int2)floor(O.xy / 50.0);
uint h = ((uint)q.x * 73856093u) ^ ((uint)q.y * 19349663u);
h ^= h >> 16; h *= 0x45d9f3bu; h ^= h >> 16;
float r[7];
[unroll] for (int k = 0; k < 7; ++k)
{
	h = h * 747796405u + 2891336453u;
	uint w = ((h >> ((h >> 28) + 4u)) ^ h) * 277803737u;
	w = (w >> 22) ^ w;
	r[k] = (float)(w >> 8) / 16777216.0;
}
float speed = 0.4 + 1.4 * r[0];
float phase = 6.2832 * r[1];
float bearing = 6.2832 * r[2];
float strength = 0.55 + 0.9 * r[3];
float mv = 3.0 + 9.0 * r[4];
float rest = 2.0 + 13.0 * r[5];
float off = r[6] * (mv + rest);
float c = fmod(T + off, mv + rest);
float ease = min(1.2, 0.35 * mv);
float win = smoothstep(0.0, ease, c) * (1.0 - smoothstep(mv - ease, mv, c));
float om = 2.1 * speed;
float s1 = 0.35 + 0.7 * sin(T * om + phase) + 0.3 * sin(T * om * 1.7 + phase * 2.3);
float s2 = 0.3 * sin(T * om * 1.31 + phase * 1.9);
float z = max(W.z, 0.0);
float up = clamp(z / max(R, 1.0), 0.0, 2.0);
float a = Bend * (0.45 + max(S, 0.0)) * K * strength * win * pow(up, 1.5);
float2 d = float2(cos(bearing), sin(bearing));
float3 o = float3(d * (a * s1) + float2(-d.y, d.x) * (a * s2), 0.0);
o.z = -dot(o.xy, o.xy) / (2.0 * max(z, 100.0));
float tw = T * (5.0 + 3.0 * speed) + dot(W, float3(0.013, 0.017, 0.011)) + phase;
o += Twig * K * win * saturate(up) * float3(sin(tw), sin(tw * 1.31 + 1.0), 0.5 * sin(tw * 0.73 + 2.0));
float len = length(o);
return len > 180.0 ? o * (180.0 / len) : o;"""


def tree_numbers(x, y):
    """DEAD_HLSL's numbers of a tree at (x, y) cm: (speed, phase, bearing, strength, move, rest, off), for a check outside the editor"""
    M = 0xffffffff
    h = ((int(x // 50) & M) * 73856093 & M) ^ ((int(y // 50) & M) * 19349663 & M)
    h ^= h >> 16; h = h * 0x45d9f3b & M; h ^= h >> 16
    r = []
    for _ in range(7):
        h = (h * 747796405 + 2891336453) & M
        w = ((h >> ((h >> 28) + 4)) ^ h) * 277803737 & M
        w = (w >> 22) ^ w
        r.append((w >> 8) / 16777216.0)
    mv, rest = 3.0 + 9.0 * r[4], 2.0 + 13.0 * r[5]
    return 0.4 + 1.4 * r[0], 6.2832 * r[1], 6.2832 * r[2], 0.55 + 0.9 * r[3], mv, rest, r[6] * (mv + rest)


def crc(s): return f"{zlib.crc32(s.encode('utf-8')) & 0xffff:04x}"
def pkg(o): return o.get_path_name().split(".")[0]


def record_path():
    d = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt", "list31")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, "plants31.json")


def load_record():
    p = record_path()
    if os.path.exists(p): return json.load(open(p, encoding="utf-8"))
    return {"_doc": "983 plants (the list of 2026-12-24, PR 3; plants31.py): entries, each changed entry's materials before it ('<biome>|<index>|<mesh>'), for plants_off; "
                    "graphs, what each plant's material does to its foot; feet, each mesh's outline; trees, the dead trees' copies"}


def save_record(d):
    with open(record_path(), "w", encoding="utf-8", newline="\n") as f:
        json.dump(d, f, indent=1, ensure_ascii=False, sort_keys=True); f.write("\n")


# ================================================================================================ the graphs
class Graphs:
    """a base material's and its functions' text, exported once each"""
    def __init__(self): self.dir = tempfile.mkdtemp(prefix="plants31_"); self.got = {}

    def get(self, path):
        if path in self.got: return self.got[path]
        a = unreal.load_asset(path); r = None
        if a:
            f = os.path.join(self.dir, f"{a.get_name()}_{crc(path)}.t3d")
            t = unreal.AssetExportTask()
            for k, v in (("object", a), ("filename", f), ("automated", True), ("prompt", False), ("replace_identical", True)): t.set_editor_property(k, v)
            if unreal.Exporter.run_asset_export_task(t) and os.path.exists(f):
                b = open(f, "rb").read()
                r = wpo_judge31.parse(b.decode("utf-16") if b[:2] in (b"\xff\xfe", b"\xfe\xff") else b.decode("utf-8", "replace"))
                if not r["nodes"]: r = None
        self.got[path] = r
        return r

    def judge(self, mat):
        """(terms, notes) of a material as its instance's switches have it; terms None when its graph could not be read"""
        base = mat.get_base_material(); m = self.get(pkg(base))
        if m is None: return None, ["its graph could not be read"]
        fns, todo = {}, [m]
        while todo:
            for n in todo.pop()["nodes"].values():
                p = n["fn"]
                if not p or p in fns or p.endswith("/SimpleGrassWind"): continue
                f = self.get(p)
                if f: fns[p] = f; todo.append(f)
        sw = {}
        if isinstance(mat, unreal.MaterialInstance):
            for nm in unreal.MaterialEditingLibrary.get_static_switch_parameter_names(base):
                try: sw[str(nm)] = bool(unreal.MaterialEditingLibrary.get_material_instance_static_switch_parameter_value(mat, nm))
                except Exception: pass
        j = wpo_judge31.Judge(m, fns, sw)
        return j.run(), sorted("not read: " + a for a in j.asked) + j.notes


def slots(F, sources=None):
    """the material each slot of an entry draws (sources: its recorded overrides in place of its own)"""
    ov = list(F.get_editor_property("materials")) if sources is None else sources
    sm = [s.get_editor_property("material_interface") for s in F.get_editor_property("mesh").get_editor_property("static_materials")]
    return [(ov[i] if i < len(ov) and ov[i] else s) for i, s in enumerate(sm)]


def plain(base):
    """a base's name, and the source's when it is 977 blend's copy of one (M28B_<name>_<crc>)"""
    m = re.fullmatch(r"M28B_(.+)_[0-9a-f]{4}", base)
    return [base] + ([m.group(1)] if m else [])


# ================================================================================================ the dead trees' copies
def ensure_scalar(mpc):
    sps = list(mpc.get_editor_property("scalar_parameters"))
    if any(str(s.get_editor_property("parameter_name")) == SCALAR for s in sps): return False
    sp = unreal.CollectionScalarParameter(); sp.set_editor_property("parameter_name", SCALAR); sp.set_editor_property("default_value", 1.0)
    mpc.set_editor_property("scalar_parameters", sps + [sp])
    unreal.EditorAssetLibrary.save_loaded_asset(mpc, only_if_is_dirty=False)
    return True


def tree_graph(m, mpc):
    MEL = unreal.MaterialEditingLibrary
    def n(cls, x, y, **pr):
        e = MEL.create_material_expression(m, cls, -3600 + x, 3600 + y)
        for k, v in pr.items(): e.set_editor_property(k, v)
        try: e.set_editor_property("desc", "rdl31")
        except Exception: pass
        return e
    def link(a, b, i): assert MEL.connect_material_expressions(a, "", b, i), (m.get_name(), "not connected", i)
    lp = n(unreal.MaterialExpressionLocalPosition, 0, 0)
    tv = n(unreal.MaterialExpressionTransform, 220, 0, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
           transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(lp, tv, "")
    # (each tree's own origin. ObjectPositionWS can be the component's for an instance (MaterialTemplate.ush's bEnableObjectWorldPositionFix):
    #  the trees of a mesh on a chunk moved together, and not by the numbers of their places (w31cr))
    zero = n(unreal.MaterialExpressionConstant3Vector, 0, 120)
    op = n(unreal.MaterialExpressionTransformPosition, 220, 120, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE,
           transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    link(zero, op, "")
    ins = [("W", tv), ("O", op), ("T", n(unreal.MaterialExpressionTime, 0, 240)),
           ("S", n(unreal.MaterialExpressionCollectionParameter, 0, 360, collection=mpc, parameter_name="Strength")),
           ("K", n(unreal.MaterialExpressionCollectionParameter, 0, 480, collection=mpc, parameter_name="Sway28"))]
    for i, (nm, par, v) in enumerate((("Bend", "D31Bend", BEND_CM), ("R", "D31RefH", REF_H_CM), ("Twig", "D31Twig", TWIG_CM))):
        ins.append((nm, n(unreal.MaterialExpressionScalarParameter, 0, 600 + 120 * i, parameter_name=par, default_value=v, group="DeadTree31")))
    cu = n(unreal.MaterialExpressionCustom, 600, 240, code=DEAD_HLSL, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, description=DESC)
    cis = []
    for nm, _ in ins: ci = unreal.CustomInput(); ci.set_editor_property("input_name", nm); cis.append(ci)
    cu.set_editor_property("inputs", cis)
    for nm, e in ins: link(e, cu, nm)
    al = n(unreal.MaterialExpressionCollectionParameter, 600, 600, collection=mpc, parameter_name=SCALAR)
    le = n(unreal.MaterialExpressionLinearInterpolate, 1000, 240)
    ga = sa = None
    if m.get_editor_property("use_material_attributes"):
        ga = n(unreal.MaterialExpressionGetMaterialAttributes, 600, 0); sa = n(unreal.MaterialExpressionSetMaterialAttributes, 1300, 0)
    r = str(unreal.RDPlants31.lerp_wpo31(m, cu, al, le, ga, sa))
    if r: raise RuntimeError(f"{m.get_name()}: {r}")


class Copies:
    def __init__(self, mpc, report): self.mpc = mpc; self.report = report; self.bases = {}; self.chain = {}; self.made = self.kept = 0

    def base(self, b):
        EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
        bp = b.get_path_name()
        if bp in self.bases: return self.bases[bp]
        dst = f"{HERE}/M31V_{b.get_name()}_{crc(bp)}"; fresh = not EAL.does_asset_exist(dst)
        c = EAL.duplicate_asset(pkg(b), dst) if fresh else unreal.load_asset(dst)
        assert c, ("no copy", bp)
        try:
            if fresh: tree_graph(c, self.mpc); self.made += 1
            else:
                # (a copy made before: its node's code brought to this file's)
                r = str(unreal.RDWind30.sway30(c, DESC, DEAD_HLSL, self.mpc, SCALAR)); self.kept += 1
                assert r.startswith("1|0|"), (c.get_name(), "its DeadTree31 node", r)
            c.set_editor_property("used_with_instanced_static_meshes", True)
            # (Nanite's bounds grown by the largest offset: ours is at most 180 cm, the pack's own kept if it asks more)
            c.set_editor_property("max_world_position_offset_displacement", max(BOUND_CM, float(c.get_editor_property("max_world_position_offset_displacement"))))
            errs = list(MEL.recompile_material(c) or [])
            assert not errs, (c.get_name(), "does not compile", errs[:3])
            EAL.save_loaded_asset(c, only_if_is_dirty=False)
        except Exception:
            # (a half-made copy would be taken for a whole one by the next run)
            if fresh and EAL.does_asset_exist(dst): EAL.delete_asset(dst)
            raise
        self.bases[bp] = c
        return c

    def of(self, src):
        """a slot's material on our base: its chain of instances copied, or an instance of ours over a bare base"""
        EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
        key = src.get_path_name()
        if key in self.chain: return self.chain[key]
        if isinstance(src, unreal.MaterialInstanceConstant):
            par = src.get_editor_property("parent"); pc = self.base(par) if isinstance(par, unreal.Material) else self.of(par)
            dst = f"{HERE}/{src.get_name()}_T31_{crc(key)}"
            c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else EAL.duplicate_asset(pkg(src), dst)
        else:
            assert isinstance(src, unreal.Material), (key, "is no material or constant instance")
            pc = self.base(src); nm = f"MI31T_{src.get_name()}_{crc(key)}"; dst = f"{HERE}/{nm}"
            c = unreal.load_asset(dst) if EAL.does_asset_exist(dst) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                nm, HERE, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        assert c, ("no copy", key)
        if c.get_editor_property("parent") != pc: MEL.set_material_instance_parent(c, pc)
        EAL.save_loaded_asset(c, only_if_is_dirty=False)
        self.chain[key] = c
        return c


LOW_ALL = ("bush", "flower", "grass", "log", "reed", "crop", "litter")
# (bases whose offset lifts a plant though the graph reads as held: MM_Foliage's Pivot Painter without its textures (list 29's PR 3))
LIFTS = ("MM_Foliage",)


def ours(m): return bool(m) and m.get_path_name().startswith(HERE + "/")


# ================================================================================================ the parts
def mat_lift(mesh):
    """a wide, low mat's (its width over 2.5 times its height) plane to stand on (cm over its pivot): half the height under which three in four
    of its cells begin, so its body lies on the ground and not on its few lowest blades (the user's picture of 2026-12-24); 0 for any other"""
    V = []
    for s in range(mesh.get_num_sections(0)):
        V += [(v.x, v.y, v.z) for v in unreal.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, s)[0]]
    if len(V) < 3: return 0.0
    x0, y0 = min(v[0] for v in V), min(v[1] for v in V); w = max(max(v[0] for v in V) - x0, max(v[1] for v in V) - y0)
    if w < 2.5 * (max(v[2] for v in V) - min(v[2] for v in V)): return 0.0
    c, low = max(w / 24.0, 1e-3), {}
    for x, y, z in V:
        k = (int((x - x0) / c), int((y - y0) / c)); low[k] = min(low.get(k, 1e9), z)
    z = sorted(low.values())
    return max(0.0, 0.5 * z[min(len(z) - 1, int(0.75 * len(z)))])


def each_entry(bios, only=BIOMES):
    """(biome's index, entry's index, record key, entry) of the volcanic biomes (only None: of every biome)"""
    for bi, B in enumerate(bios):
        bn = str(B.get_editor_property("name")).lower()
        if only is not None and bn not in only: continue
        for fi, F in enumerate(B.get_editor_property("foliage")):
            m = F.get_editor_property("mesh")
            if m: yield bi, fi, f"{bn}|{fi}|{pkg(m)}", F


def write_back(g, bios, new):
    """new: {(bi, fi): entry}: each entry into its list, each list into its biome, the biomes into the generator (all of them are copies)"""
    for bi in sorted({k[0] for k in new}):
        B = bios[bi]; fol = list(B.get_editor_property("foliage"))
        for (b, fi), F in new.items():
            if b == bi: fol[fi] = F
        B.set_editor_property("foliage", fol); bios[bi] = B
    g.set_editor_property("wild_biomes", bios)


def save_level():
    assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level(), "brokenspire not saved"


def part_plants(g, report):
    mpc = unreal.load_asset(MPC); assert mpc, "no MPC_RD_Wind (890 wind makes it)"
    have = {str(s.get_editor_property("parameter_name")) for s in mpc.get_editor_property("scalar_parameters")}
    assert {"Strength", "Sway28"} <= have, ("MPC_RD_Wind has not Strength and Sway28 (977 wind)", sorted(have))
    bios = list(g.get_editor_property("wild_biomes")); rec = load_record()
    assert set(BIOMES) <= {str(B.get_editor_property("name")).lower() for B in bios}, "a volcanic biome is missing"
    entries = rec.setdefault("entries", {}); plan = []
    for bi, fi, key, F in each_entry(bios):
        cur = list(F.get_editor_property("materials"))
        if not any(ours(m) for m in cur): entries[key] = [m.get_path_name() if m else "" for m in cur]
        src = [unreal.load_asset(p) if p else None for p in entries.get(key, [])]
        plan.append((bi, fi, key, F, str(F.get_editor_property("kind")), slots(F, src), src))
    save_record(rec)                    # (before anything changes: plants_off can always put it back)

    # ---- the graphs
    G = Graphs(); graphs, bob, tree_bases = {}, {}, set()
    for B in bios:
        for F in B.get_editor_property("foliage"):
            if F.get_editor_property("mesh") and str(F.get_editor_property("kind")) == "tree":
                tree_bases |= {n for m in slots(F) if m and m.get_base_material() for n in plain(m.get_base_material().get_name())}
    feet, moving, unread = {}, {}, []
    for bi, fi, key, F, kind, mats, src in plan:
        if kind not in LOW + ("tree",): continue
        mesh = F.get_editor_property("mesh"); mn = mesh.get_name(); bx = mesh.get_bounding_box(); hcm = max(1.0, bx.max.z - bx.min.z)
        sc = 0.5 * (F.get_editor_property("scale_min") + F.get_editor_property("scale_max"))
        if mn not in feet:
            band = max(2.0, min(0.15 * hcm, 25.0 / max(sc, 0.05)))
            pts = list(unreal.RDPlants31.foot_points31(mesh, band)); col = str(unreal.RDPlants31.foot_color31(mesh, max(1.0, 0.08 * hcm)))
            up = mat_lift(mesh) if kind in LOW and not FLAT.search(mn) else 0.0
            if up > 0.0: pts = [unreal.Vector(p.x, p.y, max(p.z, up)) for p in pts]
            feet[mn] = {"band_cm": round(band, 1), "points": pts, "color": col, "h_cm": round(hcm, 1), "mat_cm": round(up, 1)}
        cp = feet[mn]["color"].split("|")
        foot = None if cp[0] == "error" else dict(zip("RGBA", (float(v) for v in cp[1:5])))
        for m in mats:
            b = m.get_base_material() if m else None
            if not b: continue
            gk = f"{mn}|{pkg(m)}"
            if gk not in graphs:
                ts, notes = G.judge(m)
                graphs[gk] = {"base": b.get_name(), "kind": kind, "verdict": wpo_judge31.verdict(ts, foot) if ts is not None else "unread",
                              "terms": wpo_judge31.say(ts) if ts is not None else [], "notes": notes, "foot_color": feet[mn]["color"]}
                if ts is None: unread.append(gk)
                elif any("time" in t for t in ts): moving[gk] = True
            r = graphs[gk]
            if kind in LOW and r["verdict"] in ("bobs", "shifts"): bob.setdefault(b.get_name(), set()).add(mn)
    assert not unread, ("graphs not read", unread)
    names = []
    for bn in sorted(bob):
        if bn.startswith("M28W_"): report.append(f"plants: {bn} (977's own sway) reads as bobbing on {sorted(bob[bn])}: not listed, LOOK"); continue
        if set(plain(bn)) & tree_bases: report.append(f"plants: {bn} bobs {sorted(bob[bn])} but trees wear it: not listed, LOOK"); continue
        for x in plain(bn):
            if x not in names: names.append(x)
    report.append(f"plants: {len(graphs)} materials on meshes read; bobbing or off their foot: " + ("; ".join(f"{b} ({', '.join(sorted(bob[b]))})" for b in sorted(bob)) or "none"))

    # ---- every biome's low plants whose pack's offset lifts them, by mesh (w31b: the volcanoes' floating bushes were its neighbours' plants,
    #      blended in, and the bearberry's mats, whose base list 29 names and the wind's set gave their offset back)
    bob_meshes, bob_why = [], {}
    for B in bios:
        for F in B.get_editor_property("foliage"):
            mesh = F.get_editor_property("mesh")
            if not mesh or str(F.get_editor_property("kind")) not in LOW_ALL or mesh.get_name() in bob_why: continue
            mn = mesh.get_name(); bx = mesh.get_bounding_box()
            cp = str(unreal.RDPlants31.foot_color31(mesh, max(1.0, 0.08 * (bx.max.z - bx.min.z)))).split("|")
            foot = None if cp[0] == "error" else dict(zip("RGBA", (float(v) for v in cp[1:5])))
            for m in slots(F):
                b = m.get_base_material() if m else None
                if not b or b.get_name().startswith(("M28W_", "M28B_M28W_")): continue
                ts, _ = G.judge(m); v = wpo_judge31.verdict(ts, foot) if ts is not None else "unread"
                if v in ("bobs", "shifts", "unread") or b.get_name() in LIFTS:
                    bob_why[mn] = f"{b.get_name()}: {v}"; bob_meshes.append(mesh); break
    report.append(f"plants: {len(bob_meshes)} low plants of every biome drawn without their pack's offset: {sorted(bob_why)}")

    # ---- the dead trees
    ensure_scalar(mpc); C = Copies(mpc, report); tops, trees, new, others = [], {}, {}, set()
    n_clump, no_foot = 0, set()
    for bi, fi, key, F, kind, mats, src in plan:
        mesh = F.get_editor_property("mesh"); mn = mesh.get_name(); out = src
        if kind == "tree":
            mv = [bool(m) and moving.get(f"{mn}|{pkg(m)}", False) for m in mats]
            if any(mv) and DEAD.search(mn):
                out = [C.of(m) if k else (src[i] if i < len(src) else None) for i, (m, k) in enumerate(zip(mats, mv))]
                for m, k in zip(out, mv):
                    if k and m not in tops: tops.append(m)
                trees[mn] = [m.get_path_name() if m else "" for m in out]
            elif any(mv): others.add(mn)
            elif DEAD.search(mn): trees.setdefault(mn, "still")
        F.set_editor_property("materials", out)
        cl = kind in LOW + ("tree",) and not FLAT.search(mn) and len(feet[mn]["points"]) >= 3
        if kind in LOW + ("tree",) and not FLAT.search(mn) and not cl: no_foot.add(mn)
        F.set_editor_property("clump31", cl); F.set_editor_property("foot31", feet[mn]["points"] if cl else [])
        n_clump += cl; new[(bi, fi)] = F
    # (the same meshes where another biome lays them, blended into the volcanoes: held by their outline too (w31cr: a neighbour's grass 7 cm up))
    held = {}
    for (b_, f_), F in new.items():
        if F.get_editor_property("clump31"): held[F.get_editor_property("mesh").get_name()] = F.get_editor_property("foot31")
    n_other = 0
    for bi, fi, key, F in each_entry(bios, None):
        mn = F.get_editor_property("mesh").get_name()
        if (bi, fi) in new or mn not in held or str(F.get_editor_property("kind")) not in LOW: continue
        F.set_editor_property("clump31", True); F.set_editor_property("foot31", held[mn]); new[(bi, fi)] = F; n_other += 1
    report.append(f"plants: {n_other} entries of other biomes with the same meshes held too")
    assert tops, "no dead tree of the volcanic biomes has a material that moves: the graphs or the names are wrong"
    write_back(g, bios, new)
    g.set_editor_property("wild_bob_bases31", names); g.set_editor_property("wild_bob_meshes31", bob_meshes)
    g.set_editor_property("wild_dead_tree_mats31", tops)
    g.set_editor_property("wild_wind_mats28", [m for m in g.get_editor_property("wild_wind_mats28") if m and not ours(m)] + tops)
    if g.get_editor_property("wind_collection") != mpc: g.set_editor_property("wind_collection", mpc)
    g.modify(); save_level()
    rec["graphs"] = graphs; rec["bob_bases"] = names; rec["bob_meshes"] = bob_why; rec["trees"] = trees
    rec["feet"] = {k: {"band_cm": v["band_cm"], "mat_cm": v["mat_cm"], "h_cm": v["h_cm"], "color": v["color"], "points": [[round(p.x, 1), round(p.y, 1), round(p.z, 1)] for p in v["points"]]} for k, v in feet.items()}
    save_record(rec)
    # (read back off the generator: a struct changed in a copy only would show here)
    back = [(k, F) for _, _, k, F in each_entry(list(g.get_editor_property("wild_biomes")))]
    n_c = sum(1 for _, F in back if F.get_editor_property("clump31") and len(F.get_editor_property("foot31")) >= 3)
    n_t = sum(1 for _, F in back if any(ours(m) for m in F.get_editor_property("materials")))
    assert n_c == n_clump and n_t > 0, ("not written back", n_c, n_clump, n_t)
    report.append(f"plants: {n_c} of {len(back)} entries held by their outline; bases listed {names}; {n_t} dead tree entries on {len(tops)} materials "
                  f"({C.made} bases copied, {C.kept} kept): " + ", ".join(f"{k}{' (still: left)' if v == 'still' else ''}" for k, v in sorted(trees.items())))
    if no_foot: report.append(f"plants: no outline read (left as they were): {sorted(no_foot)}")
    if others: report.append(f"plants: trees that move and are not called dead (left): {sorted(others)}")
    # (the first copies, M31T_: their instances stand on the new base)
    for p in unreal.EditorAssetLibrary.list_assets(HERE, recursive=False):
        if p.split("/")[-1].startswith("M31T_") and not unreal.EditorAssetLibrary.find_package_referencers_for_asset(p.split(".")[0]): unreal.EditorAssetLibrary.delete_asset(p.split(".")[0])
    del plan, new, back, bios; gc.collect()


def part_plants_off(g, report):
    rec = load_record(); entries = rec.get("entries", {}); bios = list(g.get_editor_property("wild_biomes")); new = {}; n = 0; lost = []
    for bi, fi, key, F in each_entry(bios, None):
        cur = list(F.get_editor_property("materials"))
        if any(ours(m) for m in cur):
            if key not in entries: lost.append(key)
            F.set_editor_property("materials", [unreal.load_asset(p) if p else None for p in entries.get(key, [])]); n += 1
        F.set_editor_property("clump31", False); F.set_editor_property("foot31", [])
        new[(bi, fi)] = F
    write_back(g, bios, new)
    g.set_editor_property("wild_bob_bases31", []); g.set_editor_property("wild_bob_meshes31", []); g.set_editor_property("wild_dead_tree_mats31", [])
    g.set_editor_property("wild_wind_mats28", [m for m in g.get_editor_property("wild_wind_mats28") if m and not ours(m)])
    g.modify(); save_level()
    report.append(f"plants_off: {n} entries' materials put back" + (f"; with no record, their mesh's own: {lost}" if lost else ""))
    del new, bios; gc.collect()


if __name__ == "__main__":
    # (outside the editor: how many combinations 40, 100 and 400 trees scattered over a stand have, binned as RDL31bCode bins them)
    import random
    def b(v, lo, hi, n): return max(0, min(n - 1, int((v - lo) / (hi - lo) * n)))
    def code(t): return b(t[0], .4, 1.8, 4), b(t[1], 0, 6.2832, 4), b(t[2], 0, 6.2832, 8), b(t[4], 3, 12, 3), b(t[5], 2, 15, 3)
    rnd = random.Random(31)
    for n in (40, 100, 400):
        ts = [tree_numbers(9.1e6 + rnd.uniform(-1e4, 1e4), -4.2e6 + rnd.uniform(-1e4, 1e4)) for _ in range(n)]
        print(n, "trees:", len({code(t) for t in ts}), "combinations; speeds", round(min(t[0] for t in ts), 2), "to", round(max(t[0] for t in ts), 2),
              "mean", [round(sum(t[i] for t in ts) / n, 2) for i in range(7)])
    print("rule at (9100000.25, -4200013.5):", [round(v, 3) for v in tree_numbers(9100000.25, -4200013.5)])

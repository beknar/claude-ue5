"""986 forts and 986 villages: the scrap kit of the wasteland (the list of 2026-12-26, PRs 6 and 7; docs/improvements33_plan.md): blender_numpy/forts33.py's pieces (their FBX in
SourceArt/list33/fbx33, ignored, their record forts33.json: Unreal's axes, cm, the front +X) imported as /Game/RandomDungeon/List33/Kit/SM_W33_<Name> in list 32's wasteland materials
(985 waste), and written onto brokenspire's generator: KitPieces33, the houses' rows of WildHouses with their furniture (forts33_places.json, blender_numpy/forts33_layout.py).
  forts     the big fort's and the big camp's rows after the scenery's kinds, with no weight (a small one's cell takes them where it has the room); after 985 waste and 986 folk
  villages  the wasteland village's gate among VillageGates32; after 985 villages, which writes the gates and WildHouses anew
Run both again after 985 villages, 985 waste or 916; then 951 windows (the houses' openings) and 869. `=again` imports the meshes anew."""
import json, os
import unreal
import foes32_ue as F

ART = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list33")); DIR = "/Game/RandomDungeon/List33/Kit"
V = lambda a: unreal.Vector(*[float(x) for x in a[:3]])
FURN = {"W33.Bed": "Bunk", "W33.TableLong": "Table", "W33.Bench": "Bench", "W33.Throne": "Throne", "W33.Locker": "Locker"}


def jread(n): return json.load(open(os.path.join(ART, n), encoding="utf-8"))


def meshes(again):
    J = {k[7:]: v for k, v in jread("forts33.json")["pieces"].items()}; M = {}; mi = {}
    def of(slot):
        if slot not in mi: mi[slot] = F.need(f"{F.ROOT}/Places/MI_{slot}")
        return mi[slot]
    for n, v in J.items(): M[n] = F.static(os.path.join(ART, "fbx33", v["fbx"]), DIR, "SM_W33_" + n, bool(again)); F.dress(M[n], of)
    return J, M


def doors(v, M):
    out = []
    for q in v.get("doors") or []:
        if not q.get("leaf"): continue
        h = unreal.RDWildHouseDoor(); h.set_editor_property("leaf", M[q["leaf"].replace("SM_W33_", "")]); h.set_editor_property("pivot", V(q["hinge"])); h.set_editor_property("width", float(q["width"])); out.append(h)
    return out


def piece(m, adjust=None, solid=True):
    p = unreal.RDPiece(); b = m.get_bounding_box(); p.mesh = m; p.size = b.max - b.min; p.collision = solid
    if adjust: p.set_editor_property("adjust", adjust)
    return p


def base(P, g, again):
    """the pieces with their lights, smoke, doors and turning parts; the houses' rows; the furniture"""
    J, M = meshes(again); H = jread("forts33_places.json")["furniture"]; ks = []; hs = []; tb = g.get_editor_property("pieces")
    for k in [k for k in tb.keys() if str(k).startswith("W33.")]: tb.pop(k)
    for k, n in FURN.items(): tb[unreal.Name(k)] = piece(M[n])
    for n, v in J.items():
        if n.startswith("Door_") or n == "WindPump_Wheel": continue
        o = unreal.RDVillagePiece32(); o.id = unreal.Name(n); o.mesh = M[n]; L = []; r = v.get("room"); house = n in H; o.smoke = [V(a) for a in v.get("smoke") or []]
        for q in v.get("lights") or []:
            l = unreal.RDVillageLight32(); l.at = V(q["at"]); l.candelas = float(q["candelas"]); l.color = unreal.LinearColor(*[float(x) for x in q["color"]], 1.0); l.radius = float(q["radius"]); l.lamp = bool(q.get("lamp")); l.night = False; L.append(l)
        o.lights = L
        if v.get("wheel"): w = unreal.RDVillageMove32(); w.mesh = M["WindPump_Wheel"]; w.at = V(v["wheel"]["at"]); w.axis = V((1, 0, 0)); w.spin = 11.0; o.moves = [w]
        if r: o.floor_z = float(r["floor_z"]); o.set_editor_property("min", unreal.Vector2D(r["x0"], r["y0"])); o.set_editor_property("max", unreal.Vector2D(r["x1"], r["y1"]))
        if house:
            h = unreal.RDWildHouse(); h.set_editor_property("mesh", M[n]); h.set_editor_property("floor_z", o.floor_z); h.set_editor_property("doors", doors(v, M)); h.set_editor_property("furn33", H[n])
            h.set_editor_property("min", unreal.Vector2D(r["x0"] + 10, r["y0"] + 10)); h.set_editor_property("max", unreal.Vector2D(r["x1"] - 10, r["y1"] - 10)); hs.append(h)
        else: o.doors = doors(v, M)
        ks.append(o)
    # (the villages' and camps' chimneys and barrels: list 32 left them the far camps' column, a pale cylinder close by)
    smoke = unreal.load_asset("/Game/MERIDIAN/VOL31_14WidowSt/VFX/NS_Smoke_Chimney_01a"); assert smoke; g.set_editor_property("village_smoke32", smoke)
    g.set_editor_property("pieces", tb); g.set_editor_property("kit_pieces33", ks); mine = lambda h: h.get_editor_property("mesh") and h.get_editor_property("mesh").get_path_name().startswith(DIR)
    old = [h for h in g.get_editor_property("wild_houses") if not mine(h)]; g.set_editor_property("wild_houses", old + hs)
    P(f"kit: {len(M)} meshes, {len(ks)} pieces, {len(hs)} houses after {len(old)}, {sum(len(k.lights) for k in ks)} lights"); return J, M


def forts(P, level, again=""):
    les, g = level("brokenspire"); J, M = base(P, g, again); ids = {str(k.id) for k in g.get_editor_property("kit_pieces33")}; rows = jread("forts33_places.json")["kinds"]; have = list(g.get_editor_property("wild_scenery_kinds"))
    names = {str(k.get_editor_property("name")) for k in have}; mon = [str(m.get_editor_property("name")) for m in g.get_editor_property("monsters")]; folk = [str(t.get_editor_property("name")) for t in g.get_editor_property("townsfolk")]
    items = {str(i.get_editor_property("name")) for i in g.get_editor_property("items")}; table = [str(k) for k in g.get_editor_property("wild_pieces").keys()]; kv = lambda l: dict(x.split("=", 1) for x in l.split(";") if "=" in x); out = []
    for K in rows:
        assert K["big"] in names, ("no small one", K["big"], "(985 waste)")
        for l in K["kit"]: assert l.split("|")[0] in ids, ("no piece", l)
        for l in K["posts"]: assert any(m.startswith(l.split("|")[0]) for m in mon), ("no monster", l, "(985 survivors)")
        for l in K["folk"]: assert any(n.startswith(l.split("|")[0]) for n in folk), ("no townsfolk", l[:30], "(986 folk)")
        for l in K["parts"]: q = kv(l); assert "p" not in q or any(t.startswith(q["p"]) for t in table), ("no part", l)
        for t in [t for u in K["uses"] for t in kv(u).get("things", "").split(",") if t] + [t for t in K["loot"].split(";") if t]: assert t[0] == "@" or t.split("|")[0] in items, ("no item", t)
        k = unreal.RDWildSceneryKind(); S = k.set_editor_property
        for a in ("name", "title", "text", "biomes", "parts", "loot", "uses", "folk", "keepers"): S(a, K[a])
        assert 6 <= K["reach"] <= 60, ("reach is in metres", K["name"], K["reach"]); S("weight", 0.0); S("guards", int(K["guards"])); S("map_mark33", K["mark"]); S("reach33", float(K["reach"])); S("big33", K["big"]); S("big_r33", float(K["radius"])); S("big_rise33", float(K["rise"]))
        S("kit33", K["kit"]); S("posts33", K["posts"]); S("spots33", K["spots"]); S("homes33", int(K["homes"])); out.append(k)
    mine = {K["name"] for K in rows}; g.set_editor_property("wild_scenery_kinds", [k for k in have if str(k.get_editor_property("name")) not in mine] + out); g.modify(); assert les.save_current_level()
    P("forts: " + ", ".join(f"{K['name']} {len(K['kit'])} pieces, {len(K['posts'])} raiders, {K['homes']} homes, {len(K['folk'])} people at a stand" for K in rows))


def villages(P, level, again=""):
    les, g = level("brokenspire"); J, M = base(P, g, again); tb = g.get_editor_property("pieces"); post, leaf = M["VillageGatePost"], M["VillageGateLeaf"]; k = 296.0 / 220.0
    tb[unreal.Name("W33.GatePost")] = piece(post)
    # (a village's gate is 6 m wide: the leaf 2.2 m long drawn out to 2.96; the other leaf turned half round, both its faces made)
    for n, yaw in (("L", 0.0), ("R", 180.0)): tb[unreal.Name("W33.GateLeaf" + n)] = piece(leaf, unreal.Transform(rotation=unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw), scale=unreal.Vector(1.0, k, 1.15)), False)
    d = unreal.RDGateDesign18(); d.id = unreal.Name("Waste"); d.lintel = False; d.frame = [unreal.Name("W33.GatePost")] * 2; d.frame_xf = [unreal.Transform(location=unreal.Vector(0, s * 343.0, 0)) for s in (1, -1)]
    d.leaf = [unreal.Name("W33.GateLeafL"), unreal.Name("W33.GateLeafR")]; d.leaf_xf = [unreal.Transform(location=unreal.Vector(0, s * 300.0, 0)) for s in (1, -1)]
    gs = [x for x in g.get_editor_property("village_gates32") if str(x.id) != "Waste"]; g.set_editor_property("pieces", tb); g.set_editor_property("village_gates32", gs + [d]); g.modify(); assert les.save_current_level()
    P(f"villages: the wasteland's gate after {len(gs)}")
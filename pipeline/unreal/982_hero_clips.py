"""The heroes' clips fixed in Blender for the three.js viewer, into the game (the user's of 2026-12-22: "import all animations to the unreal
game"; the fixes themselves: docs/fixed-animations.md). The game's assets are changed in place, so their users keep them.

Reads the viewer's overlay (renders/HeroViewer/blender_fix/<Hero>/: clips/*.glb, mesh.glb, clip_grips.json, strings.json, weapon_clips.json;
made by blender_numpy/anim_*_fix.py and skin_elbow_fix.py, their records in SourceArt/hero_viewer/blender_fix/).

  clips  every clip of the overlay written into its AnimSequence: the GLB's local bone tracks turned back into Unreal's axes (the exporter's
         conversion undone: a place (x, z, y) x 100, a turn (x, z, y, -w)) and set through the asset's controller, at a rate that keeps the
         fix's keys. Root lock, root motion and users stay. The two staff clips of the Warrior are new assets, copies of the maul's beside
         them. Each is read back against the GLB, raw and as the game plays it (compressed).
  cords  the bows without their strings (/Game/RandomDungeon/HeroClips/SM_Bare_<bow>) and what their cord looks like (BC_<bow>, URDBowCord).
  holds  URDClipHold on the clips that need it: the stabs' grips, the bow clips' strings, the long clips let go when she walks off.
         Run it after clips and cords.
  skins  the elbows' skin weights of the five heroes whose mesh.glb the overlay has, by each vertex's place at rest.
  fits   on every map that uses them, by the clips a weapon attacks with: the stabs (Stab1, Stab2 and Stab3's four cuts, an attack each), the
         Martial Artist's three new kicks and the two staffs' clips. The play rate is changed with the part played, so a blow comes as often as
         before and does the same damage a second. Running it twice changes nothing. `fits=<map>+<map>` some maps only.
         Run it again after any stage that writes these weapons or items anew (822, 872, 876, 910, 917, 918, 945 items, 979 blunt, 981).
  check  only reads: every clip against its GLB, and every map's weapons.

Args: <part>[,<part>...]    (C++ RD/RDClipHold.cpp; its test 868 hold982)"""
import gc, glob, json, math, os, struct, sys
import unreal

assert "claude_ue5" in unreal.Paths.get_project_file_path(), ("982: another project's editor", unreal.Paths.get_project_file_path())
EAL = unreal.EditorAssetLibrary; AL = unreal.AnimationLibrary; APE = unreal.AnimPoseExtensions
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
FIX = os.path.join(ROOT, "renders", "HeroViewer", "blender_fix")
OUT = "/Game/RandomDungeon/HeroClips"
TAGS = {"Warrior": "Warrior3", "Warlock": "DarkCaster", "Rogue": "Rogue", "Mage": "Caster", "Summoner": "Summoner4", "MartialArtist": "MartialArtist"}
MAPS = ["brokenspire", "mistward_castle", "vel_morrath", "war_engine", "sewers", "kethrys_spire", "heaven_fortress", "caves", "bunkers", "martial_arts",
        "heaven_tower", "mistward_castle_select", "random_dungeonmagic_level5", "random_dungeonmagic_level5_select", "random_dungeonmagic_level4",
        "random_dungeonmagic_level4_select", "random_dungeonmagic_level3"]
BOWS = {"SM_Bow": "/Game/Medieval_Weapons/Meshes/VOL2/SM_Bow",
        "SM_WeaponBow_01a": "/Game/HouseForge_01/Viking_Village_Props/Meshes/Props/WeaponBow/SM_WeaponBow_01a"}
REPORT = []


def folder(clip, tag):
    if "_B29_" in clip: return f"/Game/RandomDungeon/Blunt29/Anims/{tag}"
    if "_W5_" in clip: return f"/Game/RandomDungeon/Magic5/Anims/{tag}"
    return f"/Game/JRPG/{tag}Anims"


def overlay():
    """[(hero, clip, its glb, its asset)] of the viewer's overlay"""
    out = []
    for h, tag in TAGS.items():
        for g in sorted(glob.glob(os.path.join(FIX, h, "clips", "*.glb"))):
            n = os.path.basename(g)[:-4]; out.append((h, n, g, f"{folder(n, tag)}/{n}"))
    assert len(out) >= 52, ("982: the overlay is not whole", len(out), FIX)
    return out


# ---------------------------------------------------------------- a GLB's clip, in Unreal's axes
def read_glb(p):
    b = open(p, "rb").read(); n = struct.unpack_from("<I", b, 12)[0]
    return json.loads(b[20:20 + n]), b[20 + n + 8:]


def accessor(J, B, i):
    a = J["accessors"][i]; v = J["bufferViews"][a["bufferView"]]; k = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
    f, z = {5126: ("f", 4), 5121: ("B", 1), 5123: ("H", 2), 5125: ("I", 4)}[a["componentType"]]
    o = v.get("byteOffset", 0) + a.get("byteOffset", 0); st = v.get("byteStride", 0) or k * z
    if st == k * z: flat = struct.unpack_from(f"<{k * a['count']}{f}", B, o); return [flat[r * k:r * k + k] for r in range(a["count"])]
    return [struct.unpack_from(f"<{k}{f}", B, o + r * st) for r in range(a["count"])]


def clip_tracks(path):
    """{bone: {path: (times, values)}}, its length"""
    J, B = read_glb(path); an = J["animations"][0]; T = {}; L = 0.0
    for ch in an["channels"]:
        s = an["samplers"][ch["sampler"]]; assert s.get("interpolation", "LINEAR") == "LINEAR", (path, s)
        t = [x[0] for x in accessor(J, B, s["input"])]; L = max(L, t[-1])
        T.setdefault(J["nodes"][ch["target"]["node"]]["name"], {})[ch["target"]["path"]] = (t, accessor(J, B, s["output"]))
    return T, L


def at(track, ts, turn=False):
    """a track read at the rising times ts, straight between its keys"""
    t, v = track; out = []; k = 0
    for x in ts:
        while k + 2 < len(t) and t[k + 1] <= x: k += 1
        if len(t) == 1: out.append(v[0]); continue
        u = min(1.0, max(0.0, (x - t[k]) / max(t[k + 1] - t[k], 1e-9))); a, b = v[k], v[k + 1]
        if turn and sum(p * q for p, q in zip(a, b)) < 0: b = [-q for q in b]
        c = [p * (1 - u) + q * u for p, q in zip(a, b)]
        if turn: m = math.sqrt(sum(q * q for q in c)); c = [q / m for q in c]
        out.append(c)
    return out


def ue_keys(tr, ts):
    V, Q = unreal.Vector, unreal.Quat
    pos = [V(p[0] * 100.0, p[2] * 100.0, p[1] * 100.0) for p in at(tr["translation"], ts)]
    rot = [Q(q[0], q[2], q[1], -q[3]) for q in at(tr["rotation"], ts, True)]
    scl = [V(s[0], s[2], s[1]) for s in at(tr["scale"], ts)] if "scale" in tr else [V(1, 1, 1)] * len(ts)
    return pos, rot, scl


def rate_for(T, L, cm=0.02, deg=0.2):
    """the lowest rate whose frames give back every key of every track (a clip has the pack's 24 a second and a fix's own 60 or 96); a clip
    whose keys stand on no whole rate (three punches and the spinning kick) the lowest within 2 degrees at its fastest key"""
    near = None
    for r in (60, 72, 96, 100, 120, 125, 144, 150, 175, 192, 200, 240):
        n = round(L * r)
        if abs(L * r - n) > 0.02: continue
        ts = [L * k / n for k in range(n + 1)]; e = d = 0.0
        for tr in T.values():
            for p, (t, v) in tr.items():
                if p == "scale" or len(t) < 2: continue
                back = at((ts, at((t, v), ts, p == "rotation")), t, p == "rotation")
                for x, y in zip(back, v):
                    if p == "translation": e = max(e, 100 * math.dist(x, y))
                    else: d = max(d, 2 * math.degrees(math.asin(min(1.0, 0.5 * min(math.dist(x, y), math.dist(x, [-q for q in y]))))) * 2)
        if near is None and e < 0.1 and d < 2.0: near = r
        if e < cm and d < deg: return r, True
    assert near, f"982: no rate keeps a clip of {L} s"
    return near, False


def off_by(a, names, T, ts, compressed):
    """the asset's local poses at ts against the clip's: the worst bone's cm and degrees"""
    cm = deg = 0.0; who = ""
    o = unreal.AnimPoseEvaluationOptions()
    o.set_editor_property("evaluation_type", unreal.AnimDataEvalType.COMPRESSED if compressed else unreal.AnimDataEvalType.RAW)
    keys = {b: ue_keys(T[b], ts) for b in names}
    for i, t in enumerate(ts):
        p = APE.get_anim_pose_at_time(a, t, o)
        for b in names:
            x = APE.get_bone_pose(p, b, unreal.AnimPoseSpaces.LOCAL); q, r = x.rotation, keys[b][1][i]
            d = (x.translation - keys[b][0][i]).length()
            g = math.degrees(2 * math.acos(min(1.0, abs(q.x * r.x + q.y * r.y + q.z * r.z + q.w * r.w))))
            if d > cm: cm, who = d, b
            deg = max(deg, g)
    return cm, deg, who


def write_clip(a, T, L):
    r, exact = rate_for(T, L); n = int(round(L * r)); ts = [L * k / n for k in range(n + 1)]
    c = a.controller; have = [str(x) for x in AL.get_animation_track_names(a)]
    assert set(have) <= set(T), ("982: other bones", a.get_name(), sorted(set(have) - set(T))[:6])
    # (a bone the asset has no track for (the Warlock's hair in her old slashes) stays at rest, unless the clip moves it)
    still = lambda tr: all(max(abs(x - y) for x, y in zip(v, vs[0])) < 1e-4 for _, vs in tr.values() for v in vs)
    more = [b for b in T if b not in have and not still(T[b])]
    a.modify()
    c.open_bracket(unreal.Text("982"), False)
    # (a rate is taken only as a multiple or a factor of the one before: by their common factor; every key is written anew after it)
    was = c.get_model_interface().get_frame_rate(); assert was.denominator == 1, ("982: its rate", a.get_name(), was)
    for q in (math.gcd(was.numerator, r), r): c.set_frame_rate(unreal.FrameRate(q, 1), False)
    c.set_number_of_frames(unreal.FrameNumber(n), False)
    for b in more: c.add_bone_track(b, False)
    for b in have + more: assert c.set_bone_track_keys(b, *ue_keys(T[b], ts), False), ("982: keys refused", a.get_name(), b)
    c.close_bracket(False)
    # (the game's compression samples at the asset's own rate, the 24 a second of its first import)
    assert unreal.RDClipHold.set_played_rate(a, r), ("982: its rate", a.get_name(), r)
    return r, exact


def check_clip(a, T, L, fine=9):
    assert abs(a.get_play_length() - L) < 0.002, ("982: its length", a.get_name(), a.get_play_length(), L)
    names = [str(b) for b in AL.get_animation_track_names(a) if str(b) != "root"]          # (a locked root is read at rest)
    ts = [L * (k + 0.37) / fine for k in range(fine)]
    raw = off_by(a, names, T, ts, False); com = off_by(a, names, T, ts, True)
    return raw, com


def part_clips():
    worst = [0, 0, 0, 0]; lines = []
    for h, n, g, dst in overlay():
        T, L = clip_tracks(g)
        if not EAL.does_asset_exist(dst):
            src = dst[:-len("_Staff")]; assert n.endswith("_Staff") and EAL.does_asset_exist(src), ("982: no asset", dst)
            assert EAL.duplicate_asset(src, dst), ("982: not copied", dst)
        a = unreal.load_asset(dst); lock = a.get_editor_property("force_root_lock")
        r, exact = write_clip(a, T, L)
        assert a.get_editor_property("force_root_lock") == lock
        EAL.save_loaded_asset(a, only_if_is_dirty=False)
        raw, com = check_clip(a, T, L)
        assert raw[0] < 0.1 and raw[1] < (0.3 if exact else 2.2), ("982: the asset is not the clip", n, r, raw)
        assert com[0] < 0.3 and com[1] < (1.0 if exact else 2.5), ("982: compressed away from the clip", n, com)
        if exact: worst = [max(x, y) for x, y in zip(worst, (raw[0], raw[1], com[0], com[1]))]
        lines.append(f"{n} {L:.3f}s@{r}" + ("" if exact else f" (within {raw[1]:.2f} deg)"))
    REPORT.append(f"clips: {len(lines)} written, worst bone against the GLB {worst[0]:.4f} cm {worst[1]:.3f} deg raw, {worst[2]:.4f} cm {worst[3]:.3f} deg as played: " + ", ".join(lines))


# ---------------------------------------------------------------- the bows' cords
def bow_mesh(p):
    dm = unreal.DynamicMesh()
    r = unreal.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(unreal.load_asset(p), dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    return r[0] if isinstance(r, tuple) else r


def part_cords():
    S = {s["mesh"]: s for s in json.load(open(os.path.join(FIX, "Warrior", "strings.json"), encoding="utf-8"))}
    for name, src in BOWS.items():
        s = S[name]; bow = unreal.load_asset(src); assert bow, src
        # (the boxes are the viewer's: metres, y up)
        lo = [s["box"]["lo"][i] * 100 - 0.01 for i in (0, 2, 1)]; hi = [s["box"]["hi"][i] * 100 + 0.01 for i in (0, 2, 1)]
        w = s.get("wrap"); wlo = [w["lo"][i] * 100 - 0.01 for i in (0, 2, 1)] if w else None; whi = [w["hi"][i] * 100 + 0.01 for i in (0, 2, 1)] if w else None
        inside = lambda p, a, b: a[0] <= p.x <= b[0] and a[1] <= p.y <= b[1] and a[2] <= p.z <= b[2]
        slot = -1; uv = None; cut = keep = wrapped = 0; dst = f"{OUT}/SM_Bare_{name}"
        dm = bow_mesh(src); Q = unreal.GeometryScript_MeshQueries; gone = []; WP, WN, WU = [], [], []
        n = Q.get_num_triangle_i_ds(dm)
        for t in range(n):
            r = Q.get_triangle_positions(dm, t); v = [x for x in r if isinstance(x, unreal.Vector)] if isinstance(r, tuple) else []
            if len(v) != 3: continue
            st = all(inside(x, lo, hi) for x in v); wr = bool(w) and all(inside(x, wlo, whi) for x in v)
            if st or wr: gone.append(t); cut += st; wrapped += (wr and not st)
            if wr and not st:
                q = [x for x in Q.get_triangle_normals(dm, t) if isinstance(x, unreal.Vector)]
                uu = [x for x in Q.get_triangle_u_vs(dm, 0, t) if isinstance(x, unreal.Vector2D)]
                assert len(q) == 3 and len(uu) == 3, ("982 cords: a winding's corner", name, len(q), len(uu))
                WP += v; WN += q; WU += uu
            else: keep += 1
        assert cut > 0 and keep > 0, ("982 cords: no string found", name, cut, keep)
        mid = unreal.GeometryScript_Materials.get_triangle_material_id(dm, gone[0]); slot = mid[0] if isinstance(mid, tuple) else mid
        u = Q.get_triangle_u_vs(dm, 0, gone[0]); uv = next((x for x in u if isinstance(x, unreal.Vector2D)), unreal.Vector2D(0, 0)) if isinstance(u, tuple) else unreal.Vector2D(0, 0)
        il = unreal.GeometryScript_List.convert_array_to_index_list(gone, unreal.GeometryScriptIndexType.TRIANGLE)
        il = il[0] if isinstance(il, tuple) else il
        unreal.GeometryScript_MeshEdits.delete_triangles_from_mesh(dm, il)
        if not EAL.does_asset_exist(dst): assert EAL.duplicate_asset(src, dst)
        sm = unreal.load_asset(dst); o = unreal.GeometryScriptCopyMeshToAssetOptions()
        o.set_editor_property("enable_recompute_normals", False); o.set_editor_property("enable_recompute_tangents", False); o.set_editor_property("replace_materials", False)
        unreal.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm, sm, o, unreal.GeometryScriptMeshWriteLOD())
        assert len(sm.static_materials) == len(bow.static_materials)
        EAL.save_loaded_asset(sm, only_if_is_dirty=False)
        p = f"{OUT}/BC_{name}"
        d = unreal.load_asset(p) if EAL.does_asset_exist(p) else None
        if d is None:
            fac = unreal.DataAssetFactory(); fac.set_editor_property("data_asset_class", unreal.RDBowCord)
            d = unreal.AssetToolsHelpers.get_asset_tools().create_asset(f"BC_{name}", OUT, unreal.RDBowCord, fac)
        for k, v in (("bow", bow), ("bare", sm), ("material_slot", slot), ("uv", uv), ("radius", s["r"] * 100),
                     ("rest_at", unreal.Vector2D((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2)), ("rest_z", unreal.Vector2D(s["box"]["lo"][1] * 100, s["box"]["hi"][1] * 100)),
                     ("wrap_places", WP), ("wrap_normals", WN), ("wrap_u_vs", WU)): d.set_editor_property(k, v)
        EAL.save_loaded_asset(d, only_if_is_dirty=False)
        b0, b1 = bow.get_bounding_box(), sm.get_bounding_box()
        REPORT.append(f"cords {name}: {cut} of the string's and {wrapped} of its winding's triangles out of {n}, slot {slot}, radius {s['r'] * 100:.2f}, "
                      f"the bow's box {b0.min.x:.1f}..{b0.max.x:.1f} -> {b1.min.x:.1f}..{b1.max.x:.1f}")


# ---------------------------------------------------------------- what the clips say about her hands
LONG = ("_Stab1", "_Stab2", "_Stab3", "_Chi_SideKick", "_Chi_RoundhouseKick", "_Chi_SpinningKick")


def turn_of(m):
    """a turn of the hand's frame (column-major, metres, y up) in Unreal's"""
    X, Z, Y = ([m[4 * c + r] for r in (0, 2, 1)] for c in (0, 1, 2))          # (the frame's own axes swapped as its places are)
    mat = unreal.Matrix(unreal.Plane(*X, 0), unreal.Plane(*Y, 0), unreal.Plane(*Z, 0), unreal.Plane(m[12] * 100, m[14] * 100, m[13] * 100, 1))
    return mat.transform()


def part_holds():
    n = {"grips": 0, "cords": 0, "long": 0}
    for h, clip, g, dst in overlay():
        p = os.path.join(FIX, h, "clip_grips.json"); grips = [x for x in json.load(open(p, encoding="utf-8")) if x["clip"] == clip] if os.path.exists(p) else []
        p = os.path.join(FIX, h, "strings.json"); cords = [x for x in json.load(open(p, encoding="utf-8")) if x["clip"] == clip] if os.path.exists(p) else []
        long = clip.endswith(LONG); a = unreal.load_asset(dst)
        for old in AL.get_meta_data_of_class(a, unreal.RDClipHold): AL.remove_meta_data(a, old)
        if grips or cords or long:
            d = unreal.new_object(unreal.RDClipHold, outer=a)
            tl = []
            for x in grips:
                t = unreal.RDClipTurn(); t.set_editor_property("bone", x["bone"]); t.set_editor_property("turn", turn_of(x["turn"])); tl.append(t); n["grips"] += 1
            d.set_editor_property("turns", tl); cl = []
            for x in cords:
                bc = unreal.load_asset(f"{OUT}/BC_{x['mesh']}"); assert bc, ("982 holds: run cords first", x["mesh"])
                k = unreal.RDClipCord(); m = len(x["points"][0]) // 3
                k.set_editor_property("cord", bc); k.set_editor_property("points_per_key", m); k.set_editor_property("times", [float(t) for t in x["t"]])
                k.set_editor_property("points", [unreal.Vector(q[3 * i] * 0.01, q[3 * i + 2] * 0.01, q[3 * i + 1] * 0.01) for q in x["points"] for i in range(m)])
                cl.append(k); n["cords"] += 1
            d.set_editor_property("cords", cl); d.set_editor_property("let_go_when_walking", long); n["long"] += long
            AL.add_meta_data_object(a, d)
            assert len(AL.get_meta_data_of_class(a, unreal.RDClipHold)) == 1, ("982 holds: not on the clip", clip)
            EAL.save_loaded_asset(a, only_if_is_dirty=False)
    assert n["grips"] == 12 and n["cords"] == 6 and n["long"] == 9, ("982 holds", n)
    REPORT.append(f"holds: {n['grips']} grips, {n['cords']} strings, {n['long']} clips let go when she walks off")


# ---------------------------------------------------------------- the elbows' skin
def skin_of(g):
    """a GLB mesh's places and weights: (places, starts, bones, weights)"""
    J, B = read_glb(g); P = J["meshes"][0]["primitives"][0]["attributes"]; joints = [J["nodes"][i]["name"] for i in J["skins"][0]["joints"]]
    pos = accessor(J, B, P["POSITION"]); W = [{} for _ in pos]
    for k in [k for k in P if k.startswith("WEIGHTS")]:
        z = {5126: 1.0, 5121: 255.0, 5123: 65535.0}[J["accessors"][P[k]]["componentType"]]
        for d, w, j in zip(W, accessor(J, B, P[k]), accessor(J, B, P[k.replace("WEIGHTS", "JOINTS")])):
            for x, y in zip(w, j):
                if x > 0: d[joints[y]] = d.get(joints[y], 0.0) + x / z
    starts, bones, ws = [0], [], []
    for d in W:
        for k, v in d.items(): bones.append(k); ws.append(v)
        starts.append(len(bones))
    return pos, starts, bones, ws


def part_skins():
    for h, tag in TAGS.items():
        g = os.path.join(FIX, h, "mesh.glb")
        if not os.path.exists(g): continue
        (pos, starts, bones, ws), (was, s0, b0, w0) = skin_of(g), skin_of(os.path.join(ROOT, "renders", "HeroViewer", "export30", h, "mesh.glb"))
        assert pos == was, ("982 skins: the two meshes' vertices", tag)
        mesh = unreal.load_asset(f"/Game/JRPG/Character/SK_JRPG_{tag}"); arm = ["upperarm", "lowerarm"]
        places = [unreal.Vector(p[0] * 100, p[2] * 100, p[1] * 100) for p in pos]
        put = lambda dry: str(unreal.RDClipHold.set_skin_by_place(mesh, arm, places, starts, bones, ws, s0, b0, w0, dry))
        r = put(False); assert not r.startswith("error") and "seen=0" not in r, ("982 skins", tag, r)
        back = put(True); assert "|changed=0|" in back, ("982 skins: read back", tag, back)
        EAL.save_loaded_asset(mesh, only_if_is_dirty=False); REPORT.append(f"skins {tag}: {r}")


# ---------------------------------------------------------------- the weapons that attack with them
STABS = [("Stab1", 0.42, 1.12, 0.88), ("Stab2", 0.12, 0.86, 0.62), ("Stab3", 0.12, 0.71, 0.47), ("Stab3", 0.88, 1.46, 1.22), ("Stab3", 1.58, 2.08, 1.84), ("Stab3", 2.20, 2.74, 2.50)]
# (a kick's part played and its hit; and the old clip's times against the new one's, for its lights)
KICKS = {"Chi_SideKick": ((0.55, 1.48, 0.98), [(0, 0.55), (0.04, 0.62), (0.28, 0.96), (0.3, 0.98), (0.48, 1.42), (0.8, 1.48)]),
         "Chi_RoundhouseKick": ((0.22, 1.25, 0.73), [(0, 0.24), (0.3, 0.73), (0.5, 0.98), (0.8, 1.25)]),
         "Chi_SpinningKick": ((0.10, 1.25, 0.56), [(0, 0.10), (0.1, 0.16), (0.5, 0.51), (0.55, 0.56), (0.75, 0.80), (1.15, 1.25)])}
STAFFS = ("SM_Primitive_04_Weapon", "SM_W5_ShamanSTotemStaff")


def along(tab, x):
    for (a, b), (c, d) in zip(tab, tab[1:]):
        if x <= c: return b + (d - b) * (x - a) / (c - a)
    return tab[-1][1]


def want(wd):
    """(the attacks, starts, ends, hits, limb times) a weapon def should have, or None when it is none of ours"""
    names = [a.get_name() if a else "" for a in wd.get_editor_property("attacks")]
    if not names: return None
    for ch in ("Rogue", "MartialArtist"):
        if all(x.startswith(f"AS_{ch}_Stab") for x in names):
            return [f"/Game/JRPG/{ch}Anims/AS_{ch}_{s[0]}" for s in STABS], [s[1] for s in STABS], [s[2] for s in STABS], [s[3] for s in STABS], None
    k = names[0].replace("AS_MartialArtist_", "")
    if len(names) == 1 and k in KICKS:
        (s, e, h), tab = KICKS[k]
        fx = wd.get_editor_property("limb_fx"); old = abs(float(wd.get_editor_property("attack_starts")[0])) < 0.01
        return [f"/Game/JRPG/MartialArtistAnims/{names[0]}"], [s], [e], [h], ([(along(tab, l.start_at), along(tab, l.stop_at)) for l in fx] if old else None)
    m = wd.get_editor_property("mesh")
    if m and m.get_name() in STAFFS and any(x in ("AS_Warrior3_B29_Smash2H", "AS_Warrior3_B29_Swing2H") for x in names):
        f = "/Game/RandomDungeon/Blunt29/Anims/Warrior3/"
        return [f + x + ("_Staff" if x.endswith(("Smash2H", "Swing2H")) else "") for x in names], None, None, None, None
    return None


def fit(wd):
    """a weapon def put right in place; a word on it, or None when nothing had to change"""
    w = want(wd)
    if not w: return None
    clips, S, E, H, fx = w
    now = [a.get_path_name().split(".")[0] if a else "" for a in wd.get_editor_property("attacks")]
    gs, ge = [float(x) for x in wd.get_editor_property("attack_starts")], [float(x) for x in wd.get_editor_property("attack_ends")]
    same = lambda a, b: len(a) == len(b) and all(abs(x - y) < 1e-3 for x, y in zip(a, b))
    if now == clips and (S is None or (same(gs, S) and same(ge, E) and same([float(x) for x in wd.get_editor_property("hit_times")], H))): return None
    wd.set_editor_property("attacks", [unreal.load_asset(p) for p in clips])
    if S is None: return "staff"
    assert len(ge) == len(now) and len(gs) == len(now), ("982 fits: its times", str(wd.get_editor_property("name")), now, gs, ge)
    was = sum(b - a for a, b in zip(gs, ge)) / len(ge); r = float(wd.get_editor_property("play_rate")) * (sum(b - a for a, b in zip(S, E)) / len(E)) / was
    wd.set_editor_property("attack_starts", S); wd.set_editor_property("attack_ends", E); wd.set_editor_property("hit_times", H); wd.set_editor_property("play_rate", r)
    if fx is not None:
        L = list(wd.get_editor_property("limb_fx"))
        for i, (a, b) in enumerate(fx): L[i].set_editor_property("start_at", a); L[i].set_editor_property("stop_at", b)
        wd.set_editor_property("limb_fx", L)
    return "stab" if "Stab" in clips[0] else "kick"


def defs(g):
    """every weapon def of a generator or the hero menu (read only)"""
    for h in g.get_editor_property("heroes"):
        for p in ("weapons", "locked_weapons", "later_weapons"): yield from h.get_editor_property(p)
    if isinstance(g, unreal.RDHeroSelect): return
    yield from g.get_editor_property("weapons")
    for it in g.get_editor_property("items"):
        for f in it.get_editor_property("weapon_fits"): yield f.get_editor_property("weapon")


def fit_map(g):
    n = {}
    def do(L):
        hit = False
        for i, wd in enumerate(L):
            k = fit(wd)
            if k: L[i] = wd; n[k] = n.get(k, 0) + 1; hit = True
        return hit
    heroes = list(g.get_editor_property("heroes")); any_ = False
    for i, h in enumerate(heroes):
        for p in ("weapons", "locked_weapons", "later_weapons"):
            L = list(h.get_editor_property(p))
            if do(L): h.set_editor_property(p, L); heroes[i] = h; any_ = True
    if any_: g.set_editor_property("heroes", heroes)
    if not isinstance(g, unreal.RDHeroSelect):
        L = list(g.get_editor_property("weapons"))
        if do(L): g.set_editor_property("weapons", L)
        items = list(g.get_editor_property("items")); any_ = False
        for i, it in enumerate(items):
            fits = list(it.get_editor_property("weapon_fits")); ch = False
            for k, f in enumerate(fits):
                L = [f.get_editor_property("weapon")]
                if do(L): f.set_editor_property("weapon", L[0]); fits[k] = f; ch = True
            if ch: it.set_editor_property("weapon_fits", fits); items[i] = it; any_ = True
        if any_: g.set_editor_property("items", items)
    return n


def each_map(maps, go):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    for m in maps:
        p = "/Game/RandomDungeon/Maps/" + m
        if not EAL.does_asset_exist(p): REPORT.append(f"{m}: no map"); continue
        les.load_level(p, unsaved_changes_policy=unreal.LevelEditorUnsavedChangesPolicy.DISCARD); unreal.SystemLibrary.execute_console_command(None, "obj gc")
        w = ues.get_editor_world(); assert w.get_name() == m, ("982: the map open", w.get_name(), m)
        g = next(iter(unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDDungeonGenerator)), None) or next(iter(unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDHeroSelect)), None)
        assert g, ("982: no generator or hero menu", m)
        go(m, g, les); g = w = None; gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc")


def part_fits(maps):
    def go(m, g, les):
        n = fit_map(g); left = sum(1 for wd in defs(g) if want(wd) and fit(wd.copy() if hasattr(wd, "copy") else wd))
        assert left == 0, ("982 fits: read back", m, left)
        if n: g.modify(); assert les.save_current_level(), ("982: not saved", m)
        REPORT.append(f"fits {m}: {n if n else 'nothing to change'}")
    each_map(maps, go)


def part_check(maps):
    worst = [0, 0, 0, 0]; bad = []
    for h, n, g, dst in overlay():
        T, L = clip_tracks(g); a = unreal.load_asset(dst)
        if not a: bad.append(n + " no asset"); continue
        raw, com = check_clip(a, T, L, 5); worst = [max(x, y) for x, y in zip(worst, (raw[0], raw[1], com[0], com[1]))]
        if raw[0] > 0.1 or com[0] > 0.3 or max(raw[1], com[1]) > 2.5: bad.append(n)
    REPORT.append(f"check: 52 clips against their GLB, worst {['%.4f' % x for x in worst]} (cm, deg raw; cm, deg as played); not the clip: {bad or 'none'}")
    def go(m, g, les):
        n = ours = 0
        for wd in defs(g):
            if want(wd): ours += 1; n += bool(fit(wd))
        REPORT.append(f"check {m}: {ours} weapons on the clips, {n} not right")
    each_map(maps, go)


for part in (sys.argv[1] if len(sys.argv) > 1 else "").split(","):
    part, _, only = part.strip().partition("="); maps = only.split("+") if only else MAPS
    if not part: continue
    {"clips": part_clips, "cords": part_cords, "holds": part_holds, "skins": part_skins, "fits": lambda: part_fits(maps), "check": lambda: part_check(maps)}[part]()
    gc.collect()
print("982 | " + " | ".join(REPORT))

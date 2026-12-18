"""The two flails of the list of 2026-12-17's PR 17 (docs/improvements29_plan.md: "no pack has a ball and chain ... a flail is built in
Blender (handle, chain links, spiked head)"). As the plan's review (its decision 26) has it, a flail is a static handle (the weapon's
mesh: gripped, holstered, dropped and broken down as every other found weapon) with its chain and head swung in code
(C++ RD/RDList29w.cpp: URDFlail29Component), so each design is three static meshes:
- SM_Flail29_<Design>_Handle: a wooden haft along +Z from its butt (z 0), a leather grip, an iron cap and an eye ring at its top whose
  top is where the chain hangs (its "tip");
- SM_Flail29_<Design>_Link: one iron link, its middle at the origin and its length along +X (the code lays one on each of the chain's
  segments, every other one turned a quarter about its length);
- SM_Flail29_<Design>_Head: the spiked iron ball with its eye at the origin and the ball along +X (the code turns +X down the chain).
Two designs (DESIGNS): the Footman's Flail (a short haft, five links, a small head) and the Knight's Flail (a longer haft, seven links,
a heavier head with longer spikes).
Units as caltrop.py's: the scene in metres (scale_length 1), the FBX written with apply_unit_scale and FBX_SCALE_UNITS (Unreal reads
it in centimetres, 1 m as 100 cm; no global_scale: an FBX at 100 with the unit scale applied came in 100 times too big). Unreal's
axes are Blender's (x, -y, z).
Writes <out dir>/SM_Flail29_<Design>_{Handle,Link,Head}.fbx and SourceArt/list29/flail29.json (beside <out dir>: each design's
measures in Unreal's centimetres and axes, read from the meshes' own vertices: the haft's length, the tip, where the hand closes, the
link's pitch and count, the head's reach and radius), which 979 blunt reads.
blender -b -P pipeline/blender_numpy/flail29.py -- claude_ue5/SourceArt/list29/flail29"""
import bpy, bmesh, sys, os, math, json
from mathutils import Vector, Matrix

OUT = os.path.abspath(sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else "flail29_out")
os.makedirs(OUT, exist_ok=True)
JSON = os.path.join(os.path.dirname(OUT), "flail29.json")

# (metres; the hand closes at grip x the haft's length from its butt, on the leather)
DESIGNS = {
    "Footman": {"haft": 0.46, "haft_r": 0.0165, "grip": 0.26, "links": 5, "pitch": 0.042, "wire": 0.0055, "link_w": 0.024,
                "ball_r": 0.045, "spike": 0.028, "spike_r": 0.009, "eye_r": 0.012},
    "Knight": {"haft": 0.62, "haft_r": 0.0185, "grip": 0.24, "links": 7, "pitch": 0.048, "wire": 0.0065, "link_w": 0.028,
               "ball_r": 0.06, "spike": 0.04, "spike_r": 0.011, "eye_r": 0.014},
}
SEG = 16


def new_bm():
    bm = bmesh.new(); bm.loops.layers.uv.verify(); return bm


def added(bm, before):
    return [f for f in bm.faces if f not in before]


def cylinder(bm, r0, r1, z0, z1, mat, segs=SEG):
    before = set(bm.faces)
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r0, radius2=r1, depth=z1 - z0,
                          matrix=Matrix.Translation((0, 0, (z0 + z1) * 0.5)), calc_uvs=True)
    for f in added(bm, before): f.material_index = mat


def sphere(bm, r, centre, mat, u=20, v=12):
    before = set(bm.faces)
    bmesh.ops.create_uvsphere(bm, u_segments=u, v_segments=v, radius=r, matrix=Matrix.Translation(centre), calc_uvs=True)
    for f in added(bm, before): f.material_index = mat


def cone_along(bm, base, d, length, r, mat, segs=8):
    """a spike: a cone from base along d"""
    before = set(bm.faces)
    d = d.normalized()
    rot = d.to_track_quat("Z", "Y").to_matrix().to_4x4()
    m = Matrix.Translation(base + d * (length * 0.5)) @ rot
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=True, segments=segs, radius1=r, radius2=0.0005, depth=length, matrix=m, calc_uvs=True)
    for f in added(bm, before): f.material_index = mat


def sweep(bm, path, tube_r, mat, ring=10):
    """a closed tube along a closed path (a list of points): a ring, a chain link"""
    n = len(path); uv = bm.loops.layers.uv.active
    rings = []
    for i in range(n):
        p = path[i]; t = (path[(i + 1) % n] - path[i - 1]).normalized()
        a = t.orthogonal().normalized(); b = t.cross(a).normalized()
        rings.append([bm.verts.new(p + (a * math.cos(2 * math.pi * k / ring) + b * math.sin(2 * math.pi * k / ring)) * tube_r) for k in range(ring)])
    for i in range(n):
        r0, r1 = rings[i], rings[(i + 1) % n]
        for k in range(ring):
            f = bm.faces.new((r0[k], r0[(k + 1) % ring], r1[(k + 1) % ring], r1[k])); f.material_index = mat
            for li, (uu, vv) in zip(f.loops, ((i / n, k / ring), (i / n, (k + 1) / ring), ((i + 1) / n, (k + 1) / ring), ((i + 1) / n, k / ring))):
                li[uv].uv = (uu, vv)


def stadium(half_straight, end_r, centre, steps=10):
    """a stadium path in the XZ plane round centre: straights along X (half length half_straight), round ends of radius end_r"""
    pts = []
    for side in (1, -1):
        cx = centre.x + side * half_straight
        for k in range(steps + 1):
            a = -math.pi / 2 + math.pi * k / steps
            pts.append(Vector((cx + side * end_r * math.cos(a), centre.y, centre.z + side * end_r * math.sin(a))))
    return pts


def circle_xz(r, centre, steps=16):
    return [Vector((centre.x + r * math.cos(2 * math.pi * k / steps), centre.y, centre.z + r * math.sin(2 * math.pi * k / steps))) for k in range(steps)]


def to_object(bm, name, mats):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for m in mats: me.materials.append(m)
    for p in me.polygons: p.use_smooth = True
    ob = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(ob)
    return ob


def export(ob):
    bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
    path = os.path.join(OUT, ob.name + ".fbx")
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE", add_leaf_bones=False)
    return path


def ue_cm(v):
    """a Blender point (metres) in Unreal's centimetres and axes"""
    return [round(v.x * 100.0, 3), round(-v.y * 100.0, 3), round(v.z * 100.0, 3)]


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system = "METRIC"; bpy.context.scene.unit_settings.scale_length = 1.0


def material(name, rgb, rough):
    m = bpy.data.materials.new(name); m.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0); m.roughness = rough
    return m


M_WOOD = material("M_Flail29_Wood", (0.32, 0.2, 0.11), 0.75)
M_LEATHER = material("M_Flail29_Leather", (0.17, 0.09, 0.05), 0.6)
M_IRON = material("M_Flail29_Iron", (0.22, 0.22, 0.23), 0.45)

out = {"_note": "the list of 2026-12-17, PR 17: the flails made by pipeline/blender_numpy/flail29.py (Unreal's centimetres and axes, each "
                "mesh in its own space): the haft along +Z from its butt at 0; 'tip' where the chain hangs (the eye ring's top inside); "
                "'grip' where the hand closes; the link's 'pitch' (one link's middle to the next's) and its outer 'length'; the head's eye "
                "at its origin and its ball's middle at 'ball' along +X. 979 blunt reads it (the handle's frame for the grip, "
                "FRDWeaponDef::FlailTip29, FlailLinks29, FlailLinkLen29)", "designs": {}}
files = []
for name, D in DESIGNS.items():
    # ---- the haft
    bm = new_bm(); L = D["haft"]; r = D["haft_r"]
    cylinder(bm, r * 0.92, r, 0.0, L - 0.035, 0)                                         # (wood, a little thinner at the butt)
    cylinder(bm, r * 1.12, r * 1.12, L * (D["grip"] - 0.16), L * (D["grip"] + 0.16), 1)  # (the leather grip round the hand)
    sphere(bm, r * 1.55, Vector((0, 0, 0.008)), 2, 14, 10)                               # (the pommel's iron knob)
    cylinder(bm, r * 1.25, r * 1.05, L - 0.04, L, 2)                                     # (the iron cap)
    eye_r = D["eye_r"]; wire = D["wire"]
    sweep(bm, circle_xz(eye_r, Vector((0, 0, L + eye_r))), wire, 2)                      # (the eye ring the chain hangs from)
    h = to_object(bm, f"SM_Flail29_{name}_Handle", [M_WOOD, M_LEATHER, M_IRON])
    files.append(export(h))
    zs = [v.co.z for v in h.data.vertices]
    tip = Vector((0, 0, L + 2 * eye_r - wire))                                           # (the ring's top, inside: the first link hangs there)
    # ---- one link: its middle at the origin, its length along X
    bm = new_bm(); pitch = D["pitch"]; lw = D["link_w"]
    end_r = lw * 0.5 - wire * 0.5
    half = max(0.0, (pitch + 2 * wire) * 0.5 - end_r - wire * 0.5)
    sweep(bm, stadium(half, end_r, Vector((0, 0, 0))), wire, 0)
    k = to_object(bm, f"SM_Flail29_{name}_Link", [M_IRON])
    files.append(export(k))
    xs = [v.co.x for v in k.data.vertices]
    # ---- the head: its eye at the origin, the ball along +X, spikes on an icosahedron's corners and its edges' middles
    bm = new_bm(); R = D["ball_r"]
    sweep(bm, circle_xz(eye_r * 0.85, Vector((eye_r * 0.85, 0, 0))), wire, 0)
    ball = Vector((eye_r * 1.7 + wire + R * 0.92, 0, 0))
    # (a short neck from the eye into the ball, along X)
    before = set(bm.faces)
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=10, radius1=wire * 1.6, radius2=wire * 2.2, depth=ball.x - R * 0.8 - eye_r * 1.6,
                          matrix=Matrix.Translation(((eye_r * 1.6 + ball.x - R * 0.8) * 0.5, 0, 0)) @ Matrix.Rotation(math.pi / 2, 4, "Y"), calc_uvs=True)
    for f in added(bm, before): f.material_index = 0
    sphere(bm, R, ball, 0)
    phi = (1 + 5 ** 0.5) / 2
    ico = [Vector(v).normalized() for v in ((-1, phi, 0), (1, phi, 0), (-1, -phi, 0), (1, -phi, 0), (0, -1, phi), (0, 1, phi), (0, -1, -phi), (0, 1, -phi),
                                            (phi, 0, -1), (phi, 0, 1), (-phi, 0, -1), (-phi, 0, 1))]
    # (no spike into the neck: the corner nearest -X is left bare)
    ico.sort(key=lambda d: d.x)
    for d in ico[1:]:
        cone_along(bm, ball + d * (R * 0.9), d, D["spike"] + R * 0.1, D["spike_r"], 0)
    hd = to_object(bm, f"SM_Flail29_{name}_Head", [M_IRON])
    files.append(export(hd))
    hx = [v.co.x for v in hd.data.vertices]
    out["designs"][name] = {
        "handle": f"SM_Flail29_{name}_Handle", "link": f"SM_Flail29_{name}_Link", "head": f"SM_Flail29_{name}_Head",
        "haft_cm": round(L * 100.0, 2), "handle_top_cm": round(max(zs) * 100.0, 2), "tip": ue_cm(tip), "grip": ue_cm(Vector((0, 0, L * D["grip"]))),
        "grip_x": [0.0, 0.0, 1.0], "grip_y": [1.0, 0.0, 0.0], "links": D["links"], "pitch_cm": round(pitch * 100.0, 3),
        "link_length_cm": round((max(xs) - min(xs)) * 100.0, 3), "ball": ue_cm(ball), "ball_r_cm": round(R * 100.0, 2),
        "head_reach_cm": round(max(hx) * 100.0, 2), "chain_cm": round(D["links"] * pitch * 100.0, 2),
        "verts": {"handle": len(h.data.vertices), "link": len(k.data.vertices), "head": len(hd.data.vertices)}}
json.dump(out, open(JSON, "w", encoding="utf-8"), indent=1)
for f in files: print("FLAIL29", f, os.path.getsize(f), "bytes")
for n, d in out["designs"].items():
    print(f"FLAIL29 {n}: haft {d['haft_cm']} cm (top {d['handle_top_cm']}), tip {d['tip']}, grip {d['grip']}, {d['links']} links of {d['pitch_cm']} cm "
          f"(outer {d['link_length_cm']} cm), head reach {d['head_reach_cm']} cm, ball r {d['ball_r_cm']} cm")
print("FLAIL29 wrote", JSON)

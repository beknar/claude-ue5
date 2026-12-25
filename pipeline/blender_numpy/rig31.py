"""The list of 2026-12-24's walkers (clanker31.py, creature31.py import it): a small rig over kit31's parts, its clips keyed from whole poses,
its measures read from the keyed rig itself, one export.

- Metres in here, the front +X, the left side +Y, up +Z (UE = Blender (x, -y, z): the left stays the left). Every bone's rest is turned
  nowhere (it points along +Y), so a pose is written in the walker's own axes.
- `Rig.on(bone, parts...)` weights a part wholly to one bone (a rigid machine); a function of the vertex in place of the bone's name gives
  {bone: weight} (a soft creature), a list of those the part's own points' in turn.
- `Pose` places the bones from the root out in the walker's space: `rot` turns a bone in its parent's frame, `world` gives its turn
  outright, `leg` solves a thigh and a shin to an ankle, `aim` points a piston's half at the other's pivot. Only the bones named in
  `rig.moving` ever leave their pivots, so joints stay together by the rig's making; `measure` reads that they did.
- `write` keys the clips (30 a second, every bone, the first key and the last alike on a loop), exports <OUT>/SK_<name>.glb (metres) and
  .fbx (cm, the armature named "Armature": Unreal skips one named so and takes `root` as the first bone; the clips its takes)."""
import json, math, os, struct
import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector
import kit31 as K

FPS = 30
V = Vector


def rx(a): return Matrix.Rotation(a, 3, "X")
def ry(a): return Matrix.Rotation(a, 3, "Y")
def rz(a): return Matrix.Rotation(a, 3, "Z")
def place(ob, M): ob.matrix_world = M @ ob.matrix_world; return ob
def move(ob, *d): return place(ob, Matrix.Translation(d))


def toward(d, up=(0, 0, 1)):
    """the turn that takes +Z to the way d"""
    return V((0, 0, 1)).rotation_difference(V(d).normalized()).to_matrix().to_4x4()


def stick(a, b, prof, mat, seg=16, smooth=True):
    """a turned part from a to b: prof [(radius, metres along from a, or a share of the way when it is a str "0.5"), ...]"""
    a, b = V(a), V(b); L = (b - a).length
    p = [(r, float(t) * L if isinstance(t, str) else t) for r, t in prof]
    return place(K.lathe(p, (0, 0, 0), mat, seg, smooth), Matrix.Translation(a) @ toward(b - a))


def smooth01(x): x = min(1.0, max(0.0, x)); return x * x * (3 - 2 * x)


class Rig:
    def __init__(s, name): s.name = name; s.order = []; s.head = {}; s.parent = {}; s.items = []; s.moving = {"hips"}

    def bone(s, n, parent, at):
        s.order.append(n); s.parent[n] = parent; s.head[n] = V(at); return n

    def on(s, bone, *obs):
        for o in obs:
            if isinstance(o, tuple): s.items.append(o)                 # (a soft part: its object and its points' weights)
            elif isinstance(o, list): s.on(bone, *o)
            else: s.items.append((o, bone))

    def build(s, angle=38.0):
        """the parts as one mesh weighted to the armature"""
        dg = bpy.context.evaluated_depsgraph_get(); made = []
        for o, b in s.items:
            me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); me.transform(o.matrix_world)
            if o.matrix_world.determinant() < 0: me.flip_normals()
            n = bpy.data.objects.new("p", me); bpy.context.scene.collection.objects.link(n)
            if isinstance(b, str):
                n.vertex_groups.new(name=b).add(range(len(me.vertices)), 1.0, "REPLACE")
            else:
                g = {}
                for v in me.vertices:
                    w = {k: x for k, x in (b[v.index] if isinstance(b, list) else b(v.co)).items() if x > 1e-4}; t = sum(w.values())
                    for k, x in w.items():
                        if k not in g: g[k] = n.vertex_groups.new(name=k)
                        g[k].add([v.index], x / t, "REPLACE")
            made.append(n)
        for o, _ in s.items: bpy.data.objects.remove(o, do_unlink=True)
        bpy.ops.object.select_all(action="DESELECT")
        for m in made: m.select_set(True)
        bpy.context.view_layer.objects.active = made[0]
        if len(made) > 1: bpy.ops.object.join()
        ob = bpy.context.view_layer.objects.active; ob.name = ob.data.name = "SK_" + s.name
        if angle: bpy.ops.object.shade_smooth_by_angle(angle=math.radians(angle))
        for m in list(ob.modifiers): ob.modifiers.remove(m)
        bpy.ops.object.material_slot_remove_unused()
        arm = bpy.data.objects.new("Armature", bpy.data.armatures.new("Armature")); bpy.context.scene.collection.objects.link(arm)
        bpy.context.view_layer.objects.active = arm; bpy.ops.object.mode_set(mode="EDIT")
        for n in s.order:
            e = arm.data.edit_bones.new(n); e.head = s.head[n]; e.tail = s.head[n] + V((0, 0.08, 0)); e.roll = 0.0
            if s.parent[n]: e.parent = arm.data.edit_bones[s.parent[n]]; e.use_connect = False
        bpy.ops.object.mode_set(mode="OBJECT")
        ob.parent = arm; m = ob.modifiers.new("Armature", "ARMATURE"); m.object = arm
        for pb in arm.pose.bones: pb.rotation_mode = "QUATERNION"
        s.ob, s.arm = ob, arm; ob.data.calc_loop_triangles(); s.tris = len(ob.data.loop_triangles)
        # (the mesh's points and the bone that holds each most: the measures')
        s.co = np.array([v.co[:] for v in ob.data.vertices]); names = [g.name for g in ob.vertex_groups]
        s.held = np.array([s.order.index(names[max(v.groups, key=lambda g: g.weight).group]) for v in ob.data.vertices])
        return ob


class Pose:
    """one pose: each bone's place and turn in the walker's space"""
    def __init__(s, rig): s.r = rig; s.R = {}; s.P = {}

    def _parent(s, n):
        p = s.r.parent[n]
        if p is None: return Matrix.Identity(3), V((0, 0, 0)), V((0, 0, 0))
        if p not in s.R: s.rot(p)
        return s.R[p], s.P[p], s.r.head[p]

    def rot(s, n, M=None, off=(0, 0, 0)):
        R, P, h = s._parent(n)
        s.R[n] = R @ M if M is not None else R.copy(); s.P[n] = P + R @ (s.r.head[n] - h + V(off)); return s.P[n]

    def world(s, n, M, at=None):
        """the bone's turn in the walker's space; at: only for a bone that moves (rig.moving)"""
        R, P, h = s._parent(n); s.R[n] = M; s.P[n] = V(at) if at is not None else P + R @ (s.r.head[n] - h); return s.P[n]

    def at(s, n, rest_point):
        """where a point of the rest pose that bone n carries stands now"""
        if n not in s.R: s.rot(n)
        return s.P[n] + s.R[n] @ (V(rest_point) - s.r.head[n])

    def leg(s, thigh, shin, foot, ankle, foot_R, pole=(1, 0, 0)):
        """the thigh and the shin solved so that the foot's pivot is at `ankle`, the knee toward `pole`"""
        h = s.r.head; H = s.rot(thigh); A = V(ankle); l1 = (h[shin] - h[thigh]).length; l2 = (h[foot] - h[shin]).length
        d = A - H; D = min(max(d.length, abs(l1 - l2) + 1e-3), (l1 + l2) * 0.9995); u = d.normalized()
        x = (l1 * l1 - l2 * l2 + D * D) / (2 * D); y = math.sqrt(max(l1 * l1 - x * x, 0.0))
        q = V(pole); q = (q - u * q.dot(u)).normalized(); K_ = H + u * x + q * y; A2 = H + u * D

        def frame(z, side):
            z = z.normalized(); f = side.cross(z).normalized(); return Matrix((f, z.cross(f), z)).transposed()
        rest_u = (h[foot] - h[thigh]).normalized(); rq = V(pole); rq = (rq - rest_u * rq.dot(rest_u)).normalized()
        rs, ps = rest_u.cross(rq), u.cross(q)
        s.world(thigh, frame(K_ - H, ps) @ frame(h[shin] - h[thigh], rs).inverted())
        s.world(shin, frame(A2 - K_, ps) @ frame(h[foot] - h[shin], rs).inverted()); s.world(foot, foot_R)
        return (s.P[foot] - A).length

    def aim(s, n, target, rest_target):
        """the bone turned the shortest way, from its parent's turn, so that it points at `target` as it points at rest_target in the rest"""
        R, _, _ = s._parent(n); P = s.rot(n); a = R @ (V(rest_target) - s.r.head[n]); b = V(target) - P
        s.R[n] = a.rotation_difference(b).to_matrix() @ R

    def basis(s):
        """{bone: (location, quaternion)} against its parent and the rest"""
        out = {}
        for n in s.r.order:
            if n not in s.R: s.rot(n)
            R, P, h = s._parent(n); off = R.transposed() @ (s.P[n] - P) - (s.r.head[n] - h)
            out[n] = (off, (R.transposed() @ s.R[n]).to_quaternion())
        return out


def frames(rig, fn, secs):
    """the poses of a clip: fn(pose, share of the clip 0..1), sampled 30 a second, both ends in"""
    n = max(2, round(secs * FPS)); out = []; prev = {}
    for i in range(n + 1):
        p = Pose(rig); fn(p, i / n); b = p.basis()
        for k, (l, q) in b.items():
            if k in prev and prev[k].dot(q) < 0: q.negate()
            prev[k] = q
        out.append(b)
    return out


def key(arm, name, fr, unit=1.0):
    ad = arm.animation_data or arm.animation_data_create(); act = bpy.data.actions.new(name); act.use_fake_user = True
    ad.action = act
    if hasattr(ad, "action_slot") and hasattr(act, "slots") and not ad.action_slot: ad.action_slot = act.slots.new("OBJECT", arm.name)
    for i, b in enumerate(fr):
        for n, (l, q) in b.items():
            pb = arm.pose.bones[n]; pb.location = l * unit; pb.rotation_quaternion = q; pb.scale = (1, 1, 1)
            for path in ("location", "rotation_quaternion", "scale"): pb.keyframe_insert(path, frame=i, group=n)
    for fc in curves(act):
        for k in fc.keyframe_points: k.interpolation = "LINEAR"
    return act


def curves(act):
    if hasattr(act, "fcurves") and len(getattr(act, "fcurves", [])): return list(act.fcurves)
    return [fc for ly in act.layers for st in ly.strips for bag in st.channelbags for fc in bag.fcurves]


def use(arm, act):
    ad = arm.animation_data; ad.action = act
    if act is not None and hasattr(ad, "action_slot") and act.slots: ad.action_slot = act.slots[0]


def matrices(rig, act, sub=2):
    """the keyed rig read back at every frame and between them: [(seconds, {bone: matrix that carries the rest pose there})]"""
    sc = bpy.context.scene; arm = rig.arm; use(arm, act); n = int(round(act.frame_range[1])); out = []
    rest = {b.name: b.matrix_local.inverted() for b in arm.data.bones}
    for k in range(n * sub + 1):
        sc.frame_set(k // sub, subframe=(k % sub) / sub); bpy.context.view_layer.update()
        out.append((k / sub / FPS, {pb.name: pb.matrix @ rest[pb.name] for pb in arm.pose.bones}))
    return out


def joints(rig, mats):
    """how far any bone's pivot stands from its parent's hold on it, cm (the moving ones aside)"""
    worst = (0.0, "")
    for _, M in mats:
        for n in rig.order:
            p = rig.parent[n]
            if p and n not in rig.moving:
                d = ((M[n] @ rig.head[n]) - (M[p] @ rig.head[n])).length * 100
                if d > worst[0]: worst = (d, n)
    return round(worst[0], 4), worst[1]


def skinned(rig, M):
    """the mesh's points as the matrices carry them (rigid parts)"""
    A = np.array([[r[:] for r in M[n]] for n in rig.order])[rig.held]
    return np.einsum("nij,nj->ni", A[:, :3, :3], rig.co) + A[:, :3, 3]


def deform_check(rig, act, times):
    """the mesh as Blender's own armature modifier draws it against `skinned`, cm (0: the weights are whole and on the right bones)"""
    sc = bpy.context.scene; use(rig.arm, act); rest = {b.name: b.matrix_local.inverted() for b in rig.arm.data.bones}; worst = 0.0
    for t in times:
        sc.frame_set(int(t * FPS)); dg = bpy.context.evaluated_depsgraph_get(); e = rig.ob.evaluated_get(dg); me = e.to_mesh()
        co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get("co", co); e.to_mesh_clear()
        worst = max(worst, float(np.abs(co.reshape(-1, 3) - skinned(rig, {pb.name: pb.matrix @ rest[pb.name] for pb in rig.arm.pose.bones})).max()) * 100)
    return round(worst, 4)


def write(rig, clips, colours=None):
    """clips {name: frames}: <OUT>/SK_<name>.glb (metres) and .fbx (cm); the metre actions are gone after it"""
    os.makedirs(K.OUT, exist_ok=True); sc = bpy.context.scene; sc.render.fps = FPS; arm, ob = rig.arm, rig.ob; base = os.path.join(K.OUT, "SK_" + rig.name)

    def pick():
        bpy.ops.object.select_all(action="DESELECT"); arm.select_set(True); ob.select_set(True); bpy.context.view_layer.objects.active = arm

    def rest():
        use(arm, None)
        for pb in arm.pose.bones: pb.matrix_basis.identity()
        sc.frame_set(0); bpy.context.view_layer.update()
    rest(); pick()
    kw = {}
    if colours:                # (the GLB alone wears the look the viewer can draw: colours(fade, tint, along) -> r, g, b, alpha)
        a = ob.data.color_attributes["Col"].data; was = np.empty(len(a) * 4, np.float32); a.foreach_get("color", was)
        a.foreach_set("color", np.asarray(colours(was.reshape(-1, 4)), np.float32).ravel()); kw = dict(export_vertex_color="ACTIVE", export_all_vertex_colors=False)
    bpy.ops.export_scene.gltf(filepath=base + ".glb", use_selection=True, export_format="GLB", export_yup=True, export_animations=True,
                              export_animation_mode="ACTIONS", export_force_sampling=True, export_optimize_animation_size=False, **kw)
    if colours: ob.data.color_attributes["Col"].data.foreach_set("color", was); glb_unlit(base + ".glb")
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)
    # ---- centimetres
    ob.data.transform(Matrix.Scale(100.0, 4)); arm.data.transform(Matrix.Scale(100.0, 4)); sc.unit_settings.scale_length = 0.01
    for n, fr in clips.items(): key(arm, n, fr, 100.0)
    rest(); pick()
    bpy.ops.export_scene.fbx(filepath=base + ".fbx", use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False, bake_anim=True,
                             bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0,
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE", use_armature_deform_only=False, mesh_smooth_type="FACE",
                             use_tspace=False, path_mode="STRIP", colors_type="LINEAR", prioritize_active_color=True)
    return base


def read_back(fbx):
    """the FBX as another program reads it: its bones, first bone, triangles, takes, box (cm)"""
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=fbx)
    arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE"); me = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    co = np.array([(o.matrix_world @ v.co)[:] for o in me for v in o.data.vertices]) * bpy.context.scene.unit_settings.scale_length * 100
    return {"bones": len(arm.data.bones), "root": [b.name for b in arm.data.bones if b.parent is None], "triangles": sum(len(p.vertices) - 2 for o in me for p in o.data.polygons),
            "takes": sorted(a.name for a in bpy.data.actions), "colours": [c.name for o in me for c in o.data.color_attributes],
            "box": [[round(float(x), 1) for x in co.min(0)], [round(float(x), 1) for x in co.max(0)]]}


def glb_unlit(path, mode="BLEND"):
    """the GLB's materials drawn as light (unlit, the vertex colours their own, their alpha blended): the viewer's stand-in for the game's
    glowing masked material"""
    b = open(path, "rb").read(); n = struct.unpack("<I", b[12:16])[0]; J = json.loads(b[20:20 + n]); rest = b[20 + n:]
    for m in J.get("materials", []):
        m.pop("emissiveFactor", None); m["pbrMetallicRoughness"] = {"baseColorFactor": [1, 1, 1, 1], "metallicFactor": 0, "roughnessFactor": 1}
        m["extensions"] = {"KHR_materials_unlit": {}}; m["alphaMode"] = mode; m["doubleSided"] = True
    J["extensionsUsed"] = sorted(set(J.get("extensionsUsed", [])) - {"KHR_materials_emissive_strength"} | {"KHR_materials_unlit"})
    s = json.dumps(J, separators=(",", ":")).encode(); s += b" " * (-len(s) % 4)
    with open(path, "wb") as f: f.write(b[:8] + struct.pack("<I", 20 + len(s) + len(rest)) + struct.pack("<I", len(s)) + b"JSON" + s + rest)


def save_json(kit, name, rec):
    p = os.path.join(K.ART, kit + ".json"); d = json.load(open(p, encoding="utf-8")) if os.path.exists(p) else {}
    d[name] = rec; json.dump(dict(sorted(d.items())), open(p, "w", encoding="utf-8", newline="\n"), indent=1)

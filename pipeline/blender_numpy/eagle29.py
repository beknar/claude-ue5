"""The soaring bird of the peaks (the user's list of 2026-12-17, docs/improvements29.txt; its plan docs/improvements29_plan.md, PR 12: "a
lone soaring bird"; no pack of the project has an eagle, a hawk or a vulture). A low-poly golden eagle made here from shapes:
  the mesh (cm, facing +X, its wings spread along Y, its middle at the origin: the game moves it on a circle, RDList29k.cpp):
    a body (an ellipsoid 54 cm long), the neck and the head (a golden nape), a hooked beak, a fanned tail (plates), two wings of two
    plates each (2.1 m from tip to tip), each a thin box lofted through its stations; its colours as vertex colours (Col, sRGB): dark
    brown body and coverts, darker flight feathers, a pale band at the tail's root, a yellow beak with a dark tip.
  the armature ("Armature", so Unreal takes root as the first bone): root, spine, neck, head, tail, wing_l / wing2_l, wing_r / wing2_r
    (each wing two bones: the inner arm to the wrist, the hand to the tip); every vertex weighted to its part's bones, blended at the
    shoulders, the wrists, the neck and the tail's root.
  the clips (30 fps, in place: the root never moves; loops end on their first key):
    Glide  2 s: the wings held level with a little dihedral, the hands' tips flexing up and down a few degrees, the tail twisting to
           steer, the head looking from side to side
    Flap   0.8 s: one wingbeat (the arm 38 degrees up and 30 down, the hand lagging and swept back on the upstroke), the body bobbing
Writes into out_dir: SK_Peaks29_Eagle.fbx (the mesh, the armature, the two clips as takes; apply_unit_scale with FBX_SCALE_NONE in a
  scene of scale_length 0.01, as farm_animals.py and animals25.py: 1 unit a centimetre, the FBX in centimetres), and beside out_dir
  eagle29.json: its size, triangles, bones, clips; then reads the FBX back (bones, the root bone, takes, its size).
Blender: -b -P pipeline/blender_numpy/eagle29.py -- claude_ue5/SourceArt/list29/eagle29"""
import json, math, os, sys, time
import bpy
from mathutils import Vector, Quaternion

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = os.path.abspath(argv[0]) if argv and not argv[0].startswith("-") else os.path.abspath("eagle29")
JSON_OUT = os.path.join(os.path.dirname(OUT), "eagle29.json")
FPS = 30
NAME = "SK_Peaks29_Eagle"


def log(*a): print("E29", *a, flush=True)


# ================================================================================================ the mesh
class Builder:
    """vertices with their weights (bone: share) and colours (sRGB), faces as vertex indexes"""

    def __init__(self):
        self.V, self.W, self.C, self.F = [], [], [], []

    def v(self, p, w, c):
        self.V.append(Vector(p)); self.W.append(dict(w)); self.C.append(tuple(c)); return len(self.V) - 1

    def ellipsoid(self, c, r, w, col, nu=10, nv=7, colfn=None):
        c = Vector(c); top = self.v(c + Vector((0, 0, r[2])), w, colfn(0.0, 1.0) if colfn else col)
        rings = []
        for j in range(1, nv):
            th = math.pi * j / nv; ring = []
            for i in range(nu):
                ph = 2 * math.pi * i / nu
                p = c + Vector((r[0] * math.sin(th) * math.cos(ph), r[1] * math.sin(th) * math.sin(ph), r[2] * math.cos(th)))
                ring.append(self.v(p, w, colfn(math.sin(th) * math.cos(ph), math.cos(th)) if colfn else col))
            rings.append(ring)
        bot = self.v(c - Vector((0, 0, r[2])), w, colfn(0.0, -1.0) if colfn else col)
        for i in range(nu): self.F.append((top, rings[0][i], rings[0][(i + 1) % nu]))
        for j in range(len(rings) - 1):
            a, b = rings[j], rings[j + 1]
            for i in range(nu): self.F.append((a[i], b[i], b[(i + 1) % nu], a[(i + 1) % nu]))
        for i in range(nu): self.F.append((bot, rings[-1][(i + 1) % nu], rings[-1][i]))

    def cone(self, base, tip, rad, w, col, tipcol, n=6):
        base, tip = Vector(base), Vector(tip); d = (tip - base).normalized()
        a = d.cross(Vector((0, 0, 1))); a = a.normalized() if a.length > 1e-6 else Vector((0, 1, 0)); b = d.cross(a)
        ring = [self.v(base + (a * math.cos(2 * math.pi * i / n) + b * math.sin(2 * math.pi * i / n)) * rad, w, col) for i in range(n)]
        t = self.v(tip, w, tipcol); bc = self.v(base, w, col)
        for i in range(n):
            self.F.append((ring[i], ring[(i + 1) % n], t)); self.F.append((bc, ring[(i + 1) % n], ring[i]))

    def plate(self, stations):
        """a thin box lofted through stations: each (edge A, edge B, thickness, weights, colour at A, colour at B); the top over the
        bottom by the thickness along z"""
        rows = []
        for A, B, th, w, ca, cb in stations:
            A, B = Vector(A), Vector(B); h = Vector((0, 0, th / 2.0))
            rows.append((self.v(A + h, w, ca), self.v(B + h, w, cb), self.v(B - h, w, cb), self.v(A - h, w, ca)))
        for r0, r1 in zip(rows, rows[1:]):
            for k in range(4):
                self.F.append((r0[k], r1[k], r1[(k + 1) % 4], r0[(k + 1) % 4]))
        self.F.append(tuple(reversed(rows[0]))); self.F.append(tuple(rows[-1]))


BROWN, DARK, NAPE, PALE, BEAK, BEAK_TIP = (0.29, 0.19, 0.11), (0.10, 0.07, 0.05), (0.66, 0.47, 0.24), (0.80, 0.74, 0.62), (0.86, 0.72, 0.28), (0.12, 0.11, 0.10)


def mixc(a, b, t): return tuple(a[i] * (1 - t) + b[i] * t for i in range(3))


def build_mesh():
    B = Builder()
    # the body, darker underneath
    B.ellipsoid((2, 0, 0), (27, 10, 9), {"spine": 1.0}, BROWN, 10, 7, lambda fx, fz: mixc(BROWN, DARK, max(0.0, -fz) * 0.6))
    # the neck (blended into the spine and the head) and the head with its golden nape
    B.ellipsoid((27, 0, 3), (8, 6.5, 6.5), {"neck": 0.7, "spine": 0.3}, mixc(BROWN, NAPE, 0.5), 8, 6)
    B.ellipsoid((36, 0, 5), (7, 5, 5.5), {"head": 1.0}, NAPE, 8, 6, lambda fx, fz: mixc(NAPE, BROWN, max(0.0, fx) * 0.7))
    B.cone((41, 0, 4.2), (47.5, 0, 1.0), 2.2, {"head": 1.0}, BEAK, BEAK_TIP)
    # the tail: a fan, pale at its root, a dark band at its end
    B.plate([((-20, 5, 1.0), (-20, -5, 1.0), 2.0, {"spine": 0.5, "tail": 0.5}, PALE, PALE),
             ((-34, 9, 0.5), (-34, -9, 0.5), 1.6, {"tail": 1.0}, BROWN, BROWN),
             ((-48, 14, 0.0), (-48, -14, 0.0), 1.2, {"tail": 1.0}, DARK, DARK)])
    # the wings: stations along the span (y, leading edge x, trailing edge x, thickness, weights); coverts brown at the leading edge,
    # the flight feathers dark at the trailing edge and the tips
    for sd, s in (("l", 1.0), ("r", -1.0)):
        st = [(7, 14, -16, 4.0, {"spine": 0.5, f"wing_{sd}": 0.5}),
              (28, 13, -19, 3.2, {f"wing_{sd}": 1.0}),
              (50, 10, -20, 2.6, {f"wing_{sd}": 0.5, f"wing2_{sd}": 0.5}),
              (72, 4, -20, 2.0, {f"wing2_{sd}": 1.0}),
              (92, -2, -18, 1.4, {f"wing2_{sd}": 1.0}),
              (106, -8, -14, 1.0, {f"wing2_{sd}": 1.0})]
        rows = []
        for y, le, te, th, w in st:
            tip = max(0.0, (y - 60) / 46.0)
            rows.append(((le, s * y, 4.0 + 0.04 * y), (te, s * y, 4.0 + 0.04 * y), th, w, mixc(BROWN, DARK, tip * 0.8), mixc(DARK, DARK, 0)))
        if s < 0: rows = [(b_, a_, th, w, cb, ca) for a_, b_, th, w, ca, cb in rows]          # (the faces' winding the same way out)
        B.plate(rows)
    return B


BONES = [("root", None, (0, 0, 0), (0, 0, 10)),
         ("spine", "root", (-20, 0, 0), (25, 0, 2)),
         ("neck", "spine", (25, 0, 2), (32, 0, 4)),
         ("head", "neck", (32, 0, 4), (47, 0, 2)),
         ("tail", "spine", (-20, 0, 1), (-48, 0, 0)),
         ("wing_l", "spine", (2, 8, 4.3), (0, 50, 6.0)),
         ("wing2_l", "wing_l", (0, 50, 6.0), (-6, 106, 8.2)),
         ("wing_r", "spine", (2, -8, 4.3), (0, -50, 6.0)),
         ("wing2_r", "wing_r", (0, -50, 6.0), (-6, -106, 8.2))]


def build(sc):
    ad = bpy.data.armatures.new("ARM_Eagle"); arm = bpy.data.objects.new("ARM_Eagle", ad); sc.collection.objects.link(arm)
    for o in sc.objects: o.select_set(False)
    arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='EDIT')
    for name, parent, h, t in BONES:
        eb = ad.edit_bones.new(name); eb.head = h; eb.tail = t
        d = (Vector(t) - Vector(h)).normalized()
        eb.align_roll(Vector((0, 0, 1)) if abs(d.z) < 0.7 else Vector((-1, 0, 0)))          # (the local z up: a turn about local x raises a wing's tip)
        if parent: eb.parent = ad.edit_bones[parent]
        eb.use_connect = False
    bpy.ops.object.mode_set(mode='OBJECT')
    for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
    Bd = build_mesh()
    me = bpy.data.meshes.new(NAME)
    me.from_pydata([tuple(v) for v in Bd.V], [], Bd.F); me.update(calc_edges=True)
    me.validate(clean_customdata=False)
    ob = bpy.data.objects.new(NAME, me); sc.collection.objects.link(ob)
    # (the faces outward: recalculated, every shape being closed)
    bpy.context.view_layer.objects.active = ob; ob.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode='OBJECT')
    ca = me.color_attributes.new("Col", 'BYTE_COLOR', 'CORNER')
    for lp in me.loops:
        c = Bd.C[lp.vertex_index]
        if hasattr(ca.data[lp.index], "color_srgb"): ca.data[lp.index].color_srgb = (c[0], c[1], c[2], 1.0)
        else: ca.data[lp.index].color = (c[0] ** 2.2, c[1] ** 2.2, c[2] ** 2.2, 1.0)
    groups = {n: ob.vertex_groups.new(name=n) for n, *_ in BONES}
    for i, w in enumerate(Bd.W):
        tot = sum(w.values())
        for b, x in w.items(): groups[b].add([i], x / tot, 'REPLACE')
    mat = bpy.data.materials.new("M_Peaks29_Eagle"); me.materials.append(mat)
    ob.parent = arm
    md = ob.modifiers.new("Armature", 'ARMATURE'); md.object = arm
    return arm, ob, Bd


# ================================================================================================ the clips
def q_local(axis, deg): return Quaternion(Vector(axis), math.radians(deg))


def pose(t_glide=None, t_flap=None):
    """a frame's pose: each bone (location, rotation, scale) in its own axes (z up: x raises a wing, z turns the head, y twists the tail)"""
    P = {n: [Vector((0, 0, 0)), Quaternion(), Vector((1, 1, 1))] for n, *_ in BONES}
    if t_glide is not None:
        u = 2 * math.pi * t_glide / 2.0
        for sd in ("l", "r"):
            P[f"wing_{sd}"][1] = q_local((1, 0, 0), 6.0 + 1.2 * math.sin(u))
            P[f"wing2_{sd}"][1] = q_local((1, 0, 0), 4.0 + 2.5 * math.sin(u + 1.0)) @ q_local((0, 0, 1), (-1 if sd == "l" else 1) * 2.0 * math.sin(2 * u))
        P["tail"][1] = q_local((0, 1, 0), 5.0 * math.sin(u)) @ q_local((1, 0, 0), 2.0 * math.sin(2 * u))
        P["head"][1] = q_local((0, 0, 1), 14.0 * math.sin(u + 0.5))
        P["neck"][1] = q_local((0, 0, 1), 5.0 * math.sin(u + 0.3))
    if t_flap is not None:
        u = 2 * math.pi * t_flap / 0.8
        a = 4.0 + 34.0 * math.cos(u)                         # (the arm: 38 up at the beat's start, 30 down half way)
        h = 8.0 + 24.0 * math.cos(u - 0.7)                    # (the hand lagging)
        sweep = 18.0 * max(0.0, math.sin(u))                  # (swept back on the upstroke)
        for sd in ("l", "r"):
            P[f"wing_{sd}"][1] = q_local((1, 0, 0), a)
            P[f"wing2_{sd}"][1] = q_local((1, 0, 0), h - a * 0.35) @ q_local((0, 0, 1), (1 if sd == "l" else -1) * sweep)
        P["spine"][0] = Vector((0, 0, -3.0 * math.cos(u)))    # (the body bobs against the beat; its own axes: y along it, z up)
        P["tail"][1] = q_local((1, 0, 0), 3.0 * math.sin(u))
    return P


CLIPS = {"Glide": (2.0, lambda t: pose(t_glide=t)), "Flap": (0.8, lambda t: pose(t_flap=t))}


def key_action(arm, name, frames):
    ad = arm.animation_data_create()
    act = bpy.data.actions.new(name); act.use_fake_user = True; ad.action = act
    if hasattr(ad, "action_slot") and hasattr(act, "slots"):
        try: ad.action_slot = act.slots.new('OBJECT', arm.name)
        except Exception: pass
    for i, fr in enumerate(frames):
        for pb in arm.pose.bones:
            l, q, s = fr[pb.name]; pb.location = l; pb.rotation_quaternion = q; pb.scale = s
            pb.keyframe_insert("location", frame=i, group=pb.name); pb.keyframe_insert("rotation_quaternion", frame=i, group=pb.name)
            pb.keyframe_insert("scale", frame=i, group=pb.name)
    ad.action = None
    return act


def measure(arm, ob, frames):
    """the skinned mesh's box over a clip (cm) and the wing tips' height range"""
    lo, hi, tips = [1e9] * 3, [-1e9] * 3, []
    dg = bpy.context.evaluated_depsgraph_get()
    for fr in frames[::3]:
        for pb in arm.pose.bones:
            l, q, s = fr[pb.name]; pb.location = l; pb.rotation_quaternion = q; pb.scale = s
        bpy.context.view_layer.update()
        ev = ob.evaluated_get(dg); m = ev.to_mesh()
        zs = []
        for v in m.vertices:
            for k in range(3): lo[k] = min(lo[k], v.co[k]); hi[k] = max(hi[k], v.co[k])
            if abs(v.co.y) > 100: zs.append(v.co.z)
        if zs: tips.append(sum(zs) / len(zs))
        ev.to_mesh_clear()
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    return {"box_min": [round(x, 1) for x in lo], "box_max": [round(x, 1) for x in hi],
            "tip_z": [round(min(tips), 1), round(max(tips), 1)] if tips else None}


def verify(fn):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=fn)
    sc = bpy.context.scene
    arm = next((o for o in sc.objects if o.type == 'ARMATURE'), None)
    meshes = [o for o in sc.objects if o.type == 'MESH']
    if arm is not None: arm.data.pose_position = 'REST'; bpy.context.view_layer.update()
    lo = [min((o.matrix_world @ Vector(c))[k] for o in meshes for c in o.bound_box) for k in range(3)]
    hi = [max((o.matrix_world @ Vector(c))[k] for o in meshes for c in o.bound_box) for k in range(3)]
    return {"objects": [o.name for o in sc.objects], "bones": len(arm.data.bones) if arm else 0,
            "root_bone": next((b.name for b in arm.data.bones if b.parent is None), None) if arm else None,
            "triangles": sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in meshes),
            "colour_attributes": [a.name for o in meshes for a in o.data.color_attributes],
            "takes": {a.name: [round(x, 1) for x in a.frame_range] for a in bpy.data.actions},
            "size_read_back_cm": [round((hi[k] - lo[k]) * 100.0, 1) for k in range(3)]}


def main():
    t0 = time.time()
    os.makedirs(OUT, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = 0.01
    sc.render.fps = FPS; sc.render.fps_base = 1.0
    arm, ob, Bd = build(sc)
    clips = {k: [fn(i / FPS) for i in range(int(round(L * FPS)) + 1)] for k, (L, fn) in CLIPS.items()}
    lo = [min(v[k] for v in Bd.V) for k in range(3)]; hi = [max(v[k] for v in Bd.V) for k in range(3)]
    rep = {"fps": FPS, "units": "cm", "faces": "+X", "wings": "along Y", "root_motion": "none: in place",
           "size_cm": {"length_x": round(hi[0] - lo[0], 1), "span_y": round(hi[1] - lo[1], 1), "height_z": round(hi[2] - lo[2], 1),
                       "min": [round(x, 1) for x in lo], "max": [round(x, 1) for x in hi]},
           "vertices": len(Bd.V), "triangles": sum(len(f) - 2 for f in Bd.F), "bones": [b[0] for b in BONES],
           "clips": {k: {"length_s": CLIPS[k][0], "frames": len(f)} for k, f in clips.items()}}
    for k, f in clips.items(): rep["clips"][k].update(measure(arm, ob, f))
    log("built", json.dumps(rep))
    # export (the armature named so Unreal takes root as the first bone)
    arm.name = "Armature"
    acts = [key_action(arm, n, f) for n, f in clips.items()]
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    for o in sc.objects: o.select_set(False)
    arm.select_set(True); ob.select_set(True); bpy.context.view_layer.objects.active = arm
    fn = os.path.join(OUT, NAME + ".fbx")
    bpy.ops.export_scene.fbx(filepath=fn, use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False,
                             bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0, apply_unit_scale=True,
                             apply_scale_options='FBX_SCALE_NONE', use_armature_deform_only=False, mesh_smooth_type='FACE',
                             use_tspace=False, path_mode='STRIP', colors_type='SRGB')
    rep["fbx"] = os.path.basename(fn); rep["fbx_bytes"] = os.path.getsize(fn)
    for a in acts: bpy.data.actions.remove(a)
    rep["fbx_check"] = verify(fn)
    log("verify", json.dumps(rep["fbx_check"]))
    json.dump(rep, open(JSON_OUT, "w", encoding="utf-8"), indent=1)
    log("DONE", JSON_OUT, f"{time.time() - t0:.0f} s")


if __name__ == "__main__":
    main()

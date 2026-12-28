"""dino32_out.py: a dinosaur's clips measured on its skinned mesh, held against LIMITS, those that pass written as takes of one FBX, the FBX read
back, the measures into SourceArt/list32/dinos32.json, and the pictures (dino32.py stage=move)."""
import json, math, os, pickle, time
import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree
import dino32_move as M
import dino32_acts as X

# what a clip must hold to be written (h: the hip's height)
LIMITS = dict(loop_seam_cm="0.05 + 0.0005 h", planted_slide_cm="0.5 + 0.006 h", lowest_cm="-(0.6 + 0.008 h)", death_lowest_cm="-3.0", death_rest_cm="1.0 above or below the ground at most", death_trunk="0.12 h over the ground at most", death_height_share="0.75 of the standing back's height at most (0.85 for the one that sinks onto its belly: Ankylosaurus)", knee_share="in a gait each knee and elbow at least 0.1 of its thigh or upper arm under its hip or shoulder", knee_up_share="in every clip on the ground no more than 0.45 over it (a kick, a stomp, a leap), in the body's own frame", legs_straight="0.992 of the leg's length at most", through="2.0 % of the limbs' triangles through the body, the neck or the other leg at most, at any of 24 moments, over what the rest pose has", blender_cm="0.05 between numpy's skinning and Blender's own")


def lim(h): return dict(seam=0.05 + 0.0005 * h, slide=0.5 + 0.006 * h, low=-(0.6 + 0.008 * h), death=-3.0)


class Through:
    """how much of the limbs goes through the rest: pairs of triangles that cross, told by the limb's triangles"""

    def __init__(self, rig, G):
        T = G["T"][:G["skin_t"]]; d = np.array(rig.names, object)[rig.W[T].sum(1).argmax(1)]; low = ("shin", "meta", "foot", "forearm", "wrist", "hand"); self.sets = []; trunk = np.array([not x.startswith(low + ("thigh", "upperarm", "wing")) for x in d]); size = {}
        for sd in ("_l", "_r"):
            a = np.array([x.startswith(low) and x.endswith(sd) for x in d]); o = np.array([x.startswith(low + ("thigh",)) and not x.endswith(sd) for x in d])
            if a.any(): self.sets.append((T[a], T[trunk | o]))
        self.rest = self.at(rig.V)

    def at(self, V):
        n = c = 0
        for a, b in self.sets:
            A = BVHTree.FromPolygons(V[np.unique(a)].tolist(), np.unique(a, return_inverse=True)[1].reshape(-1, 3).tolist()); B = BVHTree.FromPolygons(V[np.unique(b)].tolist(), np.unique(b, return_inverse=True)[1].reshape(-1, 3).tolist()); n += len({i for i, _ in A.overlap(B)}); c += len(a)
        return 100.0 * n / max(c, 1)


def weapon_of(rig, w):
    if "tags" in w: return np.nonzero(np.isin(rig.vtag.astype(str), w["tags"]))[0]
    if "behind" in w: return np.nonzero(rig.V[:, 0] < w["behind"])[0]
    return np.nonzero(np.isin(rig.dom, [rig.ix[b] for b in w["bones"]]))[0]


def measure(mk, name, P, thr):
    rig, h = mk.rig, mk.h; L = lim(h); F = P.F; m = dict(frames=F - 1, seconds=round((F - 1) / 30, 3)); bad = []; S = rig.skin(P); mn = S.min(1)[:, 2]; m["lowest_cm"] = round(float(mn.min()), 2)
    if getattr(P, "loop", False):
        m["loop_seam_cm"] = round(float(np.linalg.norm(S[0] - S[-1], axis=1).max()), 4)
        if m["loop_seam_cm"] > L["seam"]: bad.append(f"loop seam {m['loop_seam_cm']}")
    m.update(getattr(P, "extra", {}))
    if getattr(P, "air", False): m["in_the_air"] = True
    elif not getattr(P, "end", None) and mn.min() < L["low"]: bad.append(f"lowest {mn.min():.2f}")
    if P.over.max() > 0:
        m["legs_straight"] = round(float(P.over.max()), 3)
        if P.over.max() > 0.992 and name != "Death": bad.append(f"legs straight {P.over.max():.3f}")
    if not getattr(P, "air", False) and name != "Death":
        m["knee_up_share"] = round(max((mk.knee_up(P, i) for i in rig.legs), default=0.0), 2)
        if m["knee_up_share"] > 0.45: bad.append(f"a knee at {m['knee_up_share']} of the thigh over its hip, in the body")
    sl = 0.0; v = P.info["speed"] / 30.0 if hasattr(P, "info") and "speed" in P.info else 0.0
    for id_, l in rig.legs.items():
        if hasattr(P, "feet"): on = P.feet.get(id_)
        elif hasattr(P, "moves"): on = ~P.moves[id_]
        elif getattr(P, "still", False): on = np.ones(F, bool)
        else: on = None
        if on is None or not len(l["sole"]): continue
        q = S[:, l["sole"]].astype(float).copy(); q[:, :, 0] += v * np.arange(F)[:, None]; i = 0
        while i < F:
            if not on[i]: i += 1; continue
            j = i
            while j + 1 < F and on[j + 1]: j += 1
            if j - i >= 2: sl = max(sl, float(np.linalg.norm(q[i:j + 1, :, :2] - q[i, None, :, :2], axis=2).max()))
            i = j + 1
    if hasattr(P, "feet") or hasattr(P, "moves") or getattr(P, "still", False):
        m["planted_slide_cm"] = round(sl, 2)
        if sl > L["slide"]: bad.append(f"slide {sl:.2f}")
    if v:
        # the ground's speed, read from the planted soles
        sp = []
        for id_, on in P.feet.items():
            q = S[:, rig.legs[id_]["sole"], 0].astype(float).mean(1); d = np.diff(q); k = on[1:] & on[:-1]; sp += list(-d[k] * 30)
        m["knee_share"] = round(max(mk.knee(P, i) for i in P.feet), 2)
        if m["knee_share"] > -0.1: bad.append(f"a knee at {m['knee_share']} of the thigh over its hip")
        m["ground_speed_cm_s"] = round(float(np.median(sp)), 1); m["stride_cm"] = round(P.info["stride"], 1); m["duty"] = P.info["duty"]
    at = np.unique(np.linspace(0, F - 1, 24).round().astype(int)); th = [thr.at(S[i].astype(float)) for i in at]; m["limbs_through_percent"] = round(max(0.0, max(th) - thr.rest), 2)
    if name != "Death" and m["limbs_through_percent"] > 2.0: bad.append(f"through {m['limbs_through_percent']} % at frame {int(at[int(np.argmax(th))])}")
    if getattr(P, "hit", None) is not None:
        w = weapon_of(rig, P.weapon); r = np.linalg.norm(S[:, w, :2], axis=2); f = int(P.hit); i = int(r[f].argmax()); q = S[f, w[i]]; f0 = max(0, f - 6); ff = np.unravel_index(int(r[f0:f + 9].argmax()), r[f0:f + 9].shape); ff = (ff[0] + f0, ff[1]); qq = S[ff[0], w[ff[1]]]; fr = S[f, w, 0].max(); vs = np.linalg.norm(np.diff(S[:, w], axis=0), axis=2).max() * 30
        m["hit_s"] = round(f / 30, 3); m["reach_cm"] = round(float(r[f, i]), 1); m["reach_height_cm"] = round(float(q[2]), 1); m["reach_side_deg"] = round(math.degrees(math.atan2(q[1], q[0])), 0); m["forward_cm"] = round(float(fr), 1); m["farthest_cm"] = round(float(r[ff]), 1); m["farthest_s"] = round(ff[0] / 30, 3); m["farthest_height_cm"] = round(float(qq[2]), 1); m["fastest_cm_s"] = round(float(vs), 0)
    if name == "Death":
        e = S[-1]; lo, hi = e.min(0), e.max(0); m["end_box_cm"] = [[round(float(x), 1) for x in lo], [round(float(x), 1) for x in hi]]; back = float(rig.V[rig.dom == rig.ix["pelvis"], 2].max()); tv = np.isin(rig.dom, [rig.ix[b] for b in ["pelvis"] + rig.A.names["spine"]]); m["lying_height_share"] = round(float(e[tv, 2].max()) / back, 2); m["trunk_lowest_cm"] = round(float(e[tv, 2].min()), 2)
        if mn.min() < L["death"]: bad.append(f"lowest {mn.min():.2f}")
        if abs(mn[-1]) > 1.0: bad.append(f"rests at {mn[-1]:.2f}")
        m["held_by"] = rig.names[int(rig.dom[int(e[:, 2].argmin())])]
        if m["trunk_lowest_cm"] > 0.12 * h: bad.append(f"the trunk hangs {m['trunk_lowest_cm']} over the ground, held by {m['held_by']}")
        if m["lying_height_share"] > (0.85 if rig.A.name == "Ankylosaurus" else 0.75): bad.append(f"not lying: {m['lying_height_share']}")
        z = [float(e[rig.dom == rig.ix[b], 2].min()) for b in ["head"] + rig.A.names["tail"] if (rig.dom == rig.ix[b]).any()]; m["parts_lowest_cm"] = dict(head=round(z[0], 1), tail=[round(x, 1) for x in z[1:]])
    m["refused"] = bad; return m, S


def along(rig):
    """the length down the middle of the body, tail tip to snout, whatever way the neck and tail are held"""
    A = rig.A; sp = next(p for p in A.field.prims if p.name == A.spine); a, b = (np.array(x) for x in A.seg("head")); return float(np.linalg.norm(np.diff(sp.C.astype(float), axis=0), axis=1).sum() + np.linalg.norm(b - a))


def spheres(rig, G):
    """balls down the middle, head to tail, for hits: each with its bone, its middle from the bone's beginning at rest (X forward, Y left, Z up: Unreal's Y is minus this), its radius"""
    A = rig.A; dom = rig.dom; hd = rig.V[(dom == rig.ix["head"]) & (rig.vtag == "skin")]; hb, ht = np.array(A.seg("head")[0]), np.array(A.seg("head")[1]); L = np.linalg.norm(ht - hb); u = (ht - hb) / L; t = (hd - hb) @ u; hd = hd[(t > -0.1 * L) & (t < 1.05 * L)]; hr = float(np.percentile(np.abs(hd[:, 1]), 92)); out = []; n = 2 if L > 3.0 * hr else 1
    for i in range(n): c = hb + u * L * (0.5 if n == 1 else (0.25, 0.72)[i]); out.append(("head", c, max(hr, 0.26 * L) * (1.0 if i == 0 else 0.72)))
    sp = next(p for p in A.field.prims if p.name == A.spine); C = sp.C.astype(float); R = np.maximum(sp.R[:, 0], 0.5 * (sp.R[:, 1] + sp.R[:, 2]) * 0.96).astype(float); mid = C + sp.U.astype(float) * ((sp.R[:, 1] - sp.R[:, 2]) * 0.5)[:, None]; s = np.arange(len(C)) * sp.ds; big = R.max(); names = [b for b in A.names["tail"][::-1] + ["pelvis"] + A.names["spine"] + A.names["neck"]]; H = {b: np.array(A.seg(b)[0]) for b in names}
    for gap in np.arange(1.0, 6.0, 0.1):
        ls = []; x = R[0] * 0.6
        while x < s[-1]:
            i = int(np.argmin(abs(s - x)))
            if R[i] < 0.13 * big: break
            ls.append(i); x += R[i] * gap
        if len(ls) + n <= 14: break
    from dino32_body import chain_shares
    for i in ls: w = chain_shares(A, names, mid[i:i + 1], 0.5)[0]; out.append((names[int(w.argmax())], mid[i], R[i]))
    return [dict(bone=b, offset=[round(float(x), 1) for x in c - (hb if b == "head" else H[b])], center=[round(float(x), 1) for x in c], radius=round(float(r), 1)) for b, c, r in out]


def keys_of(rig, arm, P):
    """each bone's quaternion (F, 4) and place (F, 3) in Blender's own pose axes"""
    out = {}
    for i, n in enumerate(rig.names):
        B = np.array(arm.data.bones[n].matrix_local.to_3x3()); q = P.Q.get(n); q = np.broadcast_to(M.R3, (P.F, 3, 3)) if q is None else q; Q = M.quat(B.T[None] @ q @ B[None]); s = np.ones(P.F)
        for f in range(1, P.F): s[f] = s[f - 1] * (1 if (Q[f] * Q[f - 1]).sum() >= 0 else -1)
        out[n] = (Q * s[:, None], P.off @ B if n == "pelvis" else np.zeros((P.F, 3)))
    return out


def action(arm, name, K):
    from bpy_extras import anim_utils
    ad = arm.animation_data_create(); act = bpy.data.actions.new(name); act.use_fake_user = True; ad.action = act; slot = act.slots.new('OBJECT', arm.name); ad.action_slot = slot; bag = anim_utils.action_ensure_channelbag_for_slot(act, slot)
    for n, (Q, L) in K.items():
        F = len(Q); g = bag.groups.new(n)
        for path, D_ in (("rotation_quaternion", Q), ("location", L), ("scale", np.ones((F, 3)))):
            for j in range(D_.shape[1]):
                fc = bag.fcurves.new(f'pose.bones["{n}"].{path}', index=j); fc.group = g; fc.keyframe_points.add(F); co = np.empty(F * 2); co[0::2] = np.arange(F); co[1::2] = D_[:, j]; fc.keyframe_points.foreach_set("co", co); fc.keyframe_points.foreach_set("interpolation", np.ones(F, np.int32)); fc.update()
    ad.action = None; return act


def play(arm, act):
    ad = arm.animation_data; ad.action = act
    if act is not None: ad.action_slot = act.slots[0]


def export(arm, ob, acts, sc, fp):
    old = arm.name; arm.name = "Armature"
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    for o in sc.objects: o.select_set(False)
    arm.select_set(True); ob.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=fp, use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', use_armature_deform_only=False, mesh_smooth_type='FACE', use_tspace=False, path_mode='STRIP'); arm.name = old


def pictures(rig, G, files, arm, ob, acts, met, sc, REN, dino, log):
    A = rig.A; V = G["V"]; lo, hi = V.min(0), V.max(0); L = max(hi[0] - lo[0], (hi[2] - lo[2]) * 1.5); c = (lo + hi) / 2; cam = dino.lights(sc, L); ob.data.materials.clear(); ob.data.materials.append(dino.S.material(f"{A.name}_A", files["A"])); fs = []; cols = 8
    c0 = c
    for n, act in acts.items():
        c = c0; e = met[n].get("end_box_cm"); far = 1.0
        if e and not met[n].get("in_the_air"): c = (np.minimum(lo, e[0]) + np.maximum(hi, e[1])) / 2; far = 1.28
        play(arm, act); N = int(act.frame_range[1]); hit = met[n].get("hit_s"); fr = np.linspace(0, N, cols + 1)[:-1] if met[n].get("loop_seam_cm") is not None else np.linspace(0, N, cols)
        if hit: h = hit * 30; fr = np.array([0, h * 0.45, h * 0.75, h, h + 3, h + (N - h) * 0.35, h + (N - h) * 0.7, N])
        if A.name == "Pteranodon" and not met[n].get("in_the_air"):      # (its wings shut: framed on what stands there)
            sc.frame_set(0); em = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); q = np.zeros(len(em.data.vertices) * 3); em.data.vertices.foreach_get("co", q); q = q.reshape(-1, 3); q = q * (100 if np.ptp(q[:, 2]) < 20 else 1); q0, q1 = q.min(0), q.max(0); c = (np.minimum(q0, e[0]) + np.maximum(q1, e[1])) / 2 if e else (q0 + q1) / 2; far = 1.0
        for i, f in enumerate(fr):
            sc.frame_set(int(round(f))); side = "tail" in str(met[n].get("weapon", "")); ang, el = (12, 5) if n in ("Walk", "Run", "Graze") else (50, 24) if met[n].get("in_the_air") else ((35, 32) if side else (38, 14)); w = L * (1.12 if not side else 1.35) * (1.15 if A.name == "Pteranodon" and not met[n].get("in_the_air") else 1) * far; fs.append(dino.shoot(sc, cam, os.path.join(REN, f"_{A.name}_{n}{i}.png"), c, ang, el, w, 380, 250))
    dino.sheet(fs, cols, os.path.join(REN, f"clips_{A.name}.png")); play(arm, None)


def run(dino, k, KINDS, opt, log, OUT, CACHE, REN, SRC):
    A = KINDS[k](); d = pickle.load(open(os.path.join(CACHE, A.name + ".pkl"), "rb")); G, files = d["G"], d["files"]; bpy.ops.wm.open_mainfile(filepath=os.path.join(CACHE, A.name + ".blend")); sc = bpy.context.scene; sc.render.fps = 30; arm = bpy.data.objects["Armature"]; ob = next(o for o in sc.objects if o.type == 'MESH' and o.name.startswith("SK_Dino"))
    for o in list(sc.objects):
        if o not in (arm, ob): bpy.data.objects.remove(o)
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)
    for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
    A.anim = X.anim_of(A); rig = M.Rig(A, G); mk = M.Maker(rig); clips = M.clips_of(mk) if not A.anim.get("clips") else A.anim["clips"](mk); log(f"{len(clips)} clips made"); thr = Through(rig, G); met, acts, skins = {}, {}, {}; only = opt.get("clips")
    for n, P in clips.items():
        if only and n not in only.split("+"): continue
        m, S = measure(mk, n, P, thr); met[n] = m
        if getattr(P, "hit", None) is not None: m["weapon"] = ", ".join(P.weapon.get("tags", P.weapon.get("bones", ["tail's club"])))
        a = action(arm, n, keys_of(rig, arm, P)); a.frame_range  # noqa
        acts[n] = a; f = P.F * 2 // 5; play(arm, a); sc.frame_set(f); ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); co = np.empty(len(ev.data.vertices) * 3); ev.data.vertices.foreach_get("co", co); e = float(np.linalg.norm(co.reshape(-1, 3) - S[f], axis=1).max()); play(arm, None); m["blender_cm"] = round(e, 4)
        if e > 0.05: m["refused"].append(f"Blender's skin {e:.3f} cm off")
        log(f"  {n}: " + json.dumps({q: v for q, v in m.items() if q not in ("end_box_cm", "parts_lowest_cm")}))
    if not opt.get("nopics"): pictures(rig, G, files, arm, ob, acts, met, sc, REN, dino, log); log("pictures")
    bad = [n for n in met if met[n]["refused"]]
    for n in bad: bpy.data.actions.remove(acts.pop(n)); log(f"  REFUSED {A.name} {n}: {met[n]['refused']}")
    if only: return
    fp = os.path.join(OUT, f"SK_Dino_{A.name}.fbx"); ob.data.materials.clear(); ob.data.materials.append(bpy.data.materials.new("M_Dino_" + A.name)); export(arm, ob, acts, sc, fp); V = G["V"]; T = G["T"]; lo, hi = V.min(0), V.max(0)
    rec = dict(fbx=os.path.basename(fp), textures={c: {q: os.path.basename(f) for q, f in v.items()} for c, v in files.items()}, length_cm=round(float(hi[0] - lo[0]), 1), length_along_body_cm=round(along(rig), 1), width_cm=round(float(hi[1] - lo[1]), 1), height_cm=round(float(hi[2] - lo[2]), 1), hip_cm=round(rig.h, 1), triangles=len(T), vertices=len(V), bones=len(rig.names), bone_names=rig.names, uv=G["uv_info"], bake=G.get("bake"), clips=met, body_spheres=spheres(rig, G))
    # ---- the FBX read back
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=fp); s2 = bpy.context.scene; a2 = next(o for o in s2.objects if o.type == 'ARMATURE'); m2 = [o for o in s2.objects if o.type == 'MESH']; a2.data.pose_position = 'REST'; bpy.context.view_layer.update(); q = np.concatenate([np.array([o.matrix_world @ Vector(c) for c in o.bound_box]) for o in m2]); size = (q.max(0) - q.min(0)) * 100
    rec["read_back"] = dict(triangles=sum(len(p.vertices) - 2 for o in m2 for p in o.data.polygons), bones=len(a2.data.bones), root=next(b.name for b in a2.data.bones if b.parent is None), size_cm=[round(float(x), 1) for x in size], takes={a.name.split("|")[-1]: [round(float(x), 1) for x in a.frame_range] for a in bpy.data.actions})
    ok = rec["read_back"]["triangles"] == len(T) and len(rec["read_back"]["takes"]) == len(acts) and rec["read_back"]["bones"] == len(rig.names) and abs(size[0] - (hi[0] - lo[0])) < 1; rec["read_back"]["ok"] = bool(ok); log("read back", json.dumps(rec["read_back"]))
    save(A.name, rec, opt.get("json", os.path.join(SRC, "dinos32.json"))); log(f"{A.name}: written {os.path.getsize(fp) // 1024} KB, {len(acts)} takes, refused {bad}")


def save(name, rec, fp):
    """one animal's measures into the shared json (several Blenders write it: a lock beside it)"""
    lk = fp + ".lock"
    for _ in range(600):
        try: os.close(os.open(lk, os.O_CREAT | os.O_EXCL)); break
        except FileExistsError: time.sleep(0.1)
    try:
        d = json.load(open(fp, encoding="utf-8")) if os.path.exists(fp) else {}; d["about"] = "The dinosaurs of dino32.py: centimetres, X forward, Y left, Z up (Unreal's Y is minus this); seconds at 30 frames; reach: from the root, level; body_spheres: center at rest, offset from the bone's beginning in the same axes."; d["limits"] = LIMITS; d.setdefault("animals", {})[name] = rec
        with open(fp, "w", encoding="utf-8", newline="\n") as f: f.write(pretty(d))
    finally: os.remove(lk)


def pretty(d):
    o = ["{", ' "about": ' + json.dumps(d["about"]) + ",", ' "limits": ' + json.dumps(d["limits"]) + ",", ' "animals": {']; an = sorted(d["animals"].items())
    for i, (n, r) in enumerate(an):
        o.append(f'  "{n}": {{'); ks = list(r.items())
        for j, (q, v) in enumerate(ks):
            e = "," if j < len(ks) - 1 else ""
            if q == "clips": o.append('   "clips": {'); cs = list(v.items()); o += [f'    "{c}": {json.dumps(m)}' + ("," if x < len(cs) - 1 else "") for x, (c, m) in enumerate(cs)]; o.append("   }" + e)
            else: o.append(f'   "{q}": {json.dumps(v)}' + e)
        o.append("  }" + ("," if i < len(an) - 1 else ""))
    return "\n".join(o + [" }", "}"]) + "\n"

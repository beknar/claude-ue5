"""The wasteland creatures' clips (mutants32.py imports it): whole poses from a few named values, keyed 30 a second through rig31.py, held to the ground,
measured on the skinned mesh.

A pose is a dict of values over the creature's own stance (`d.base`), angles in degrees as (roll, pitch, yaw): pitch over 0 leans forward (nose down),
yaw over 0 turns to its left, roll over 0 leans to its right.
    pel (m)  pelr  sp (shared over the spine)  nk  hd  jaw          belly, throat (m, in their parent's frame)  tail  ear  fing
    <limb>.w   where the sole's pivot stands from its rest, in the world (a planted limb)            <limb>.b   the wrist from the shoulder, in the
    trunk's frame, in shares of the limb's length (a free limb)         <limb>.m   0 the first, 1 the second         <limb>.h  the heel lifted about the
    sole's pivot       <limb>.r  the hand's or foot's own turn         <limb>.p   added to the way its elbow or knee points
    fall   1: the body rests on the ground by its lowest point; 0: it is only kept from going under it
A one-off clip is a table [(seconds, values)], each value eased through the keys that name it; a loop is a function of its share 0..1.

A limb's two bones are solved in the plane they bend in at rest, so nothing twists. The planted soles of Walk and Run go back at the clip's ground speed
exactly (its stance is that line), and the measures read it back off the skinned mesh."""
import math, os
import bpy
import numpy as np
from mathutils import Euler, Matrix, Quaternion, Vector as V
import rig31 as R31
import foekit32 as F

FPS = 30; F32 = np.float32; PI = math.pi; rad = math.radians


def turn(a): return R31.rz(rad(a[2])) @ R31.ry(rad(a[1])) @ R31.rx(rad(a[0]))
def ease(x): x = min(1.0, max(0.0, x)); return x * x * (3 - 2 * x)
def arr(v): return np.atleast_1d(np.asarray(v, float))


class Limb:
    def __init__(s, key, up, lo, end, pivot, free=False, home=None): s.key, s.up, s.lo, s.end, s.pivot, s.free, s.home = key, up, lo, end, V(pivot), free, home


def setup(d, limbs, spine, soft=()):
    """what the poses need of a creature: its limbs, the spine's shares, the skinning"""
    r = d.rig; h = r.head; d.limbs = limbs; d.spine_share = spine; d.soft = soft; r.moving = {"pelvis"} | {s[0] for s in soft}
    for L in limbs:
        a, b, c = h[L.up], h[L.lo], h[L.end]; L.l1, L.l2 = (b - a).length, (c - b).length; L.len = L.l1 + L.l2; u = (c - a).normalized(); q = b - a; q = q - u * q.dot(u); L.pole = q.normalized(); L.rel = (c - a) / L.len; L.side = u.cross(L.pole)
    W = d.W; k = np.argsort(-W, 1)[:, :4]; d.wi = k; d.ww = np.take_along_axis(W, k, 1).astype(float); d.wc = d.co.astype(float); ends = {L.end for L in limbs} | {n for n in r.order if any(r.parent[n] == L.end for L in limbs)}
    own = np.array(r.order)[W.argmax(1)]; d.own = own; d.endv = {L.key: np.nonzero(np.isin(own, [L.end] + [n for n in r.order if r.parent[n] == L.end]))[0] for L in limbs}; d.midv = np.nonzero(~np.isin(own, list(ends)))[0]


def skin(d, p, ids=None):
    """the mesh's points in a pose"""
    A = np.array([[r_[:] for r_ in p.R[n]] for n in d.rig.order]); H = np.array([d.rig.head[n][:] for n in d.rig.order]); T = np.array([p.P[n][:] for n in d.rig.order]) - np.einsum("nij,nj->ni", A, H); i = slice(None) if ids is None else ids; v = d.wc[i]; out = np.zeros_like(v)
    for k in range(4): b = d.wi[i, k]; out += d.ww[i, k][:, None] * (np.einsum("nij,nj->ni", A[b], v) + T[b])
    return out


def frame_of(z, side): z = z.normalized(); f = side.cross(z).normalized(); return Matrix((f, z.cross(f), z)).transposed()


def solve(p, L, target, pole):
    h = p.r.head; H = p.rot(L.up); d = target - H; D = min(max(d.length, abs(L.l1 - L.l2) + 1e-3), L.len * 0.9992); u = d.normalized(); x = (L.l1 ** 2 - L.l2 ** 2 + D * D) / (2 * D); y = math.sqrt(max(L.l1 ** 2 - x * x, 0)); q = pole - u * pole.dot(u)
    if q.length < 1e-4: q = V((0, 0, 1)) - u * u.z
    q.normalize(); K = H + u * x + q * y; A = H + u * D; side = u.cross(q)
    p.world(L.up, frame_of(K - H, side) @ frame_of(h[L.lo] - h[L.up], L.side).inverted()); p.world(L.lo, frame_of(A - K, side) @ frame_of(h[L.end] - h[L.lo], L.side).inverted()); return (A - target).length


def pose(d, q, lift=None, dz=0.0):
    """the pose of the values q; lift {limb: metres its end is raised}"""
    r = d.rig; h = r.head; p = R31.Pose(r); p.rot("root"); g = lambda k, n=3: q.get(k, (0,) * n); p.world("pelvis", turn(g("pelr")), h["pelvis"] + V(g("pel")) + V((0, 0, dz))); sp = np.asarray(g("sp"), float)
    for b, s in d.spine_share: p.rot(b, turn(sp * s))
    necks = [n for n in r.order if n.startswith("neck")]
    for n in necks: p.rot(n, turn(np.asarray(g("nk"), float) / len(necks)))
    p.rot("head", turn(g("hd"))); p.rot("jaw", R31.ry(rad(float(np.ravel(q.get("jaw", 0))[0]))))
    for b, par, *_ in d.soft: p.rot(b, turn(np.asarray(g(b), float) * np.array([0, 0, 0])), off=V(g(b)))
    for i, n in enumerate(n for n in r.order if n.startswith("tail")): t = np.asarray(g("tail"), float); w = np.asarray(g("tailw"), float); p.rot(n, turn((0, t[1] * (0.5 + 0.35 * i) + w[1] * i, t[2] * (0.6 + 0.4 * i) + w[2] * i)))
    e = float(np.ravel(q.get("ear", 0))[0])
    for n, y in (("ear_l", 1), ("ear_r", -1)):
        if n in h: p.rot(n, turn((-0.4 * e * y, -e, 0.3 * e * y)))
    err = {}
    for L in d.limbs:
        k = L.key; m = float(np.ravel(q.get(k + ".m", 1 if L.free else 0))[0]); up = (lift or {}).get(k, 0.0); par = r.parent[L.up]; p.rot(par) if par not in p.R else None; R = p.R[par]; ro = g(k + ".r"); T1 = T2 = None
        if m < 1:                        # (planted: the sole's pivot, the heel about it)
            Rw = R31.rz(rad(ro[2])) @ R31.ry(rad(float(np.ravel(q.get(k + ".h", 0))[0]) + ro[1])) @ R31.rx(rad(ro[0])); T1 = L.pivot + V(g(k + ".w")) + Rw @ (h[L.end] - L.pivot)
        if m > 0: b = V(q.get(k + ".b", L.home or L.rel)); b = b * min(1.0, 0.985 / max(b.length, 1e-6)); T2 = p.at(par, h[L.up]) + R @ (b * L.len)          # (never farther than the limb is long)
        T = T1 if T2 is None else T2 if T1 is None else T1.lerp(T2, m); err[k] = solve(p, L, T + V((0, 0, up)), R @ (L.pole + V(g(k + ".p"))).normalized()); Rl = p.R[L.lo] @ turn(ro); p.world(L.end, Rl if T1 is None else Rw if T2 is None else Rw.to_quaternion().slerp(Rl.to_quaternion(), m).to_matrix())
    f = float(np.ravel(q.get("fing", 0))[0])
    for n in r.order:
        if n.startswith("fingers_"): p.rot(n, R31.ry(rad(f)))
    for n in r.order:
        if n not in p.R: p.rot(n)
    p.err = err; return p


def grounded(d, q, tol=0.0, ends=0.0):
    """the pose with nothing under the ground: the body raised (or, falling, let down) by its lowest point, each hand and foot by its own"""
    fall = float(np.ravel(q.get("fall", 0))[0]); dz = 0.0; lift = {}; whole = {L.key for L in d.limbs if fall > 0.4 and getattr(d, "rigid_fall", False) and float(np.ravel(q.get(L.key + ".m", 1 if L.free else 0))[0]) > 0.97}; ids = np.concatenate([d.midv] + [d.endv[k] for k in whole])          # (a limb that has let go falls with the body)
    for it in range(14):
        p = pose(d, q, lift, dz); z = float(skin(d, p, ids)[:, 2].min()); e = -tol - z; done = True
        if e > 1e-3 or fall > 0: dz += max(e, 0) if e > 0 else e * fall; done = abs(e) < 2e-3 or (e < 0 and fall < 1)
        for L in d.limbs:
            if L.key in whole: continue
            zz = float(skin(d, p, d.endv[L.key])[:, 2].min()); up = lift.get(L.key, 0.0); e = -ends - zz
            if e > 1e-3: lift[L.key] = up + e; done = False
            elif up > 0 and e < -2e-3: lift[L.key] = max(0, up + e); done = False
        if done and it: break
    for _ in range(6):          # (whatever is under still, the body goes up by it)
        e = max([-tol - float(skin(d, p, ids)[:, 2].min())] + [-ends - float(skin(d, p, d.endv[L.key])[:, 2].min()) for L in d.limbs if L.key not in whole])
        if e < 3e-3: break
        dz += e; p = pose(d, q, lift, dz)
    return p


# ================================================================================================ keys
def pchip(T, Y, t):
    """a smooth way through the keys that never goes past them"""
    T = np.asarray(T, float); Y = np.asarray(Y, float); n = len(T)
    if n == 1: return Y[0]
    h = np.diff(T)[:, None]; dl = np.diff(Y, axis=0) / h; m = np.zeros_like(Y)
    for i in range(1, n - 1): a, b = dl[i - 1], dl[i]; w1, w2 = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]; ok = a * b > 0; m[i][ok] = ((w1 + w2)[0] / (w1[0] / np.where(ok, a, 1) + w2[0] / np.where(ok, b, 1)))[ok]
    i = int(np.clip(np.searchsorted(T, t, "right") - 1, 0, n - 2)); s = min(1, max(0, (t - T[i]) / h[i][0])); H = h[i][0]; return (2 * s ** 3 - 3 * s * s + 1) * Y[i] + (s ** 3 - 2 * s * s + s) * H * m[i] + (3 * s * s - 2 * s ** 3) * Y[i + 1] + (s ** 3 - s * s) * H * m[i + 1]


def table(d, keys):
    """the values at t seconds of a one-off clip; a value unnamed at the first key (and at the last, unless the clip ends elsewhere) is the stance's"""
    names = {k for _, v in keys for k in v}; end = keys[-1][0]; tr = {}
    for n in names:
        lim = next((L for L in d.limbs if n == L.key + ".b"), None); m0 = next((1.0 if L.free else 0.0 for L in d.limbs if n == L.key + ".m"), 0.0); dv = d.base.get(n, tuple(lim.home or lim.rel) if lim else m0); pts = [(t, v[n]) for t, v in keys if n in v]; w = max(np.size(x) for _, x in pts); dv = np.resize(arr(dv), w) if np.size(dv) != w else arr(dv)
        if pts[0][0] > 0: pts.insert(0, (0.0, dv))
        if pts[-1][0] < end and not d.stay: pts.append((end, dv))
        tr[n] = ([t for t, _ in pts], np.array([np.resize(arr(x), w) for _, x in pts]))

    def at(t): q = dict(d.base); q.update({n: tuple(pchip(T, Y, t)) for n, (T, Y) in tr.items()}); return q
    return at


def swing(d, f):
    """a loop of f(angle) over the stance, moved so that it starts at the stance itself (every one-off clip begins and ends there)"""
    z = {k: arr(v) for k, v in f(0.0).items()}; return lambda u: over(d.base, {k: tuple(arr(v) - z[k]) for k, v in f(2 * PI * u).items()})


def over(base, add):
    """a loop's own swing laid over the stance"""
    q = dict(base)
    for k, v in add.items(): q[k] = tuple(arr(q[k]) + arr(v)) if k in q and not k.endswith((".m", ".b!")) else tuple(arr(v))
    return q


def step(u, ph, duty, half, v, T, lift, heel=(0, 0), toe=0.0, x0=0.0, stay=None):
    """a sole's way in a gait: back at v while it stands, over and forward while it swings: ((x, 0, z), heel's degrees, does it stand)"""
    s = (u - ph) % 1.0
    if s < duty: k = s / duty; return (x0 + half - v * T * s, 0, 0), heel[0] * ease((k - 0.55) / 0.45), True
    k = (s - duty) / (1 - duty); Ts = (1 - duty) * T; a, b, m = -half, half, -v * Ts; x = (2 * k ** 3 - 3 * k * k + 1) * a + (k ** 3 - 2 * k * k + k) * m + (3 * k * k - 2 * k ** 3) * b + (k ** 3 - k * k) * m
    z = lift * math.sin(PI * k ** 0.85) ** 1.5; h = heel[0] + (heel[1] - heel[0]) * ease(k / 0.35) if k < 0.35 else heel[1] + (toe - heel[1]) * ease((k - 0.35) / 0.35) if k < 0.70 else toe * (1 - ease((k - 0.70) / 0.30)); return (x0 + x, 0, z), h, False


def soft_follow(d, qs, loop):
    """the hanging things swung by what carries them: d.soft [(value, the bone, its stiffness Hz, its damping, gain x y z, most)]"""
    n = len(qs) - 1 if loop else len(qs)
    for name, bone, hz, damp, gain, most in d.soft_rules:
        P = np.array([pose(d, q).at(bone, d.rig.head[bone] + V((0.15, 0, 0)))[:] for q in qs[:n]]); w = 2 * PI * hz
        if loop:
            f = np.fft.fftfreq(n, 1 / FPS) * 2 * PI; A = -(f ** 2)[:, None] * np.fft.fft(P, axis=0); X = np.real(np.fft.ifft(-A / (w * w - f ** 2 + 2j * damp * w * f)[:, None], axis=0))
        else:
            a = np.zeros_like(P); a[1:-1] = (P[2:] - 2 * P[1:-1] + P[:-2]) * FPS ** 2; X = np.zeros_like(P); x = np.zeros(3); vel = np.zeros(3)
            for i in range(n):
                for _ in range(8): acc = -w * w * x - 2 * damp * w * vel - a[i]; vel = vel + acc / FPS / 8; x = x + vel / FPS / 8
                X[i] = x
        X = most * np.tanh(X * np.array(gain) / most)
        if not loop: e = np.minimum(1, (n - 1 - np.arange(n)) / 6.0)[:, None] if not d.stay else 1; X = X * e
        for i, q in enumerate(qs): x = X[i % n]; cur = arr(q.get(name, (0, 0, 0))); q[name] = tuple(cur + (x if name in ("belly", "throat") else np.array([0, x[2], x[1]])))


def cleared(d, q, dip=0.022):
    """a loop's pose, a sole that swings held out of the ground (a planted one stays on its line, its toes at most `dip` under it as it rolls off)"""
    p = pose(d, q); lift = {}
    for L in d.limbs:
        z = float(arr(q.get(L.key + ".w", (0, 0, 0)))[2])
        if L.free or z <= 0.002: continue
        e = -dip * (1 - ease(z / 0.05)) - float(skin(d, p, d.endv[L.key])[:, 2].min())
        if e > 0: lift[L.key] = e
    return pose(d, q, lift) if lift else p


def make(d, name, secs, fn, loop, tol=0.0, ends=0.0, stay=False):
    """a clip's poses: [Pose]"""
    d.stay = stay; n = max(2, round(secs * FPS)); f = fn if callable(fn) else table(d, fn); qs = [f(i / n if loop else i / FPS) for i in range(n + 1)]; soft_follow(d, qs, loop)
    if loop: ps = [cleared(d, q) for q in qs[:-1]]; return ps + [cleared(d, qs[0])]
    return [grounded(d, q, tol, ends) for q in qs]


def bases(poses):
    out = []; prev = {}
    for p in poses:
        b = p.basis()
        for k, (l, q) in b.items():
            if k in prev and prev[k].dot(q) < 0: q.negate()
            prev[k] = q.copy()
        out.append(b)
    return out


# ================================================================================================ measures
def box(P): return [[round(float(x) * 100, 1) for x in P.min(0)], [round(float(x) * 100, 1) for x in P.max(0)]]


def gait_measure(d, poses, spec):
    """the ground speed read off the planted soles: the mesh's own points under each sole's pivot, their way back between frames"""
    v, T, duty, ph = spec["v"], spec["T"], spec["duty"], spec["phase"]; n = len(poses) - 1; sp = []; slide = 0; low = []; high = 0
    for L in d.limbs:
        if L.key not in ph: continue
        ids = d.endv[L.key]; near = ids[np.argsort(np.linalg.norm(d.wc[ids] - np.array(L.pivot), axis=1))[:6]]; X = []; t = []
        for i in range(n + 1):
            s = (i / n - ph[L.key]) % 1.0
            if s < duty - 1e-6: X.append(skin(d, poses[i], near).mean(0)); t.append(s * T)
        o = np.argsort(t); t = np.array(t)[o]; X = np.array(X)[o]; k = np.polyfit(t, X[:, 0], 1); sp.append(-k[0]); fit = np.stack([np.polyval(k, t), np.full(len(t), X[:, 1].mean()), np.full(len(t), X[:, 2].mean())], 1); slide = max(slide, float(np.linalg.norm(X - fit, axis=1).max())); high = max(high, float(np.ptp(X[:, 2])))
    return {"ground_speed_cm_s": round(float(np.mean(sp)) * 100, 1), "speed_spread_cm_s": round(float(np.ptp(sp)) * 100, 2), "slide_cm": round(slide * 100, 2)}


def reaches(poses): return round(max(max(p.err.values()) for p in poses) * 100, 2)


def strike(d, poses, rule, ids, t0=0.0, t1=9.0):
    """when and where the blow lands: `rule` ground (the striking part meets the ground), cross (it crosses the middle), reach (it is farthest out)"""
    P = [skin(d, p, ids) for p in poses]; r = range(int(t0 * FPS), min(len(P), int(t1 * FPS) + 1))
    if rule == "ground": i = next((i for i in r if P[i][:, 2].min() < 0.05), None)
    elif rule == "cross": c = [abs(P[i][:, 1].mean()) + (9 if P[i][:, 0].mean() < 0.3 else 0) for i in r]; i = r[int(np.argmin(c))]
    else: i = r[int(np.argmax([P[i][:, 0].max() for i in r]))]
    if i is None: return {"hit_s": None}
    a, b = P[max(0, i - 1)].mean(0), P[i].mean(0); return {"hit_s": round(i / FPS, 3), "reach_cm": round(float(P[i][:, 0].max()) * 100, 1), "height_cm": round(float(P[i][:, 2].mean()) * 100, 1), "side_cm": round(float(P[i][:, 1].mean()) * 100, 1), "speed_cm_s": round(float(np.linalg.norm(b - a)) * FPS * 100)}


def drawn_check(d, act, poses, at):
    """the mesh as Blender's armature draws the keyed clip against these measures' own skinning, cm"""
    R31.use(d.rig.arm, act); w = 0.0
    for i in at:
        bpy.context.scene.frame_set(i); e = d.rig.ob.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = e.to_mesh(); co = np.empty(len(me.vertices) * 3, F32); me.vertices.foreach_get("co", co); e.to_mesh_clear(); w = max(w, float(np.abs(co.reshape(-1, 3) - skin(d, poses[i])).max()))
    return round(w * 100, 3)


def write(rig, fbx, clips):
    """clips {name: bases}: the FBX in cm, the armature named "Armature", a take a clip"""
    os.makedirs(os.path.dirname(fbx), exist_ok=True); sc = bpy.context.scene; sc.render.fps = FPS; arm, ob = rig.arm, rig.ob
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)
    ob.data.transform(Matrix.Scale(100.0, 4)); arm.data.transform(Matrix.Scale(100.0, 4)); sc.unit_settings.scale_length = 0.01
    for n, fr in clips.items(): R31.key(arm, n, fr, 100.0)
    R31.use(arm, None)
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    sc.frame_set(0); bpy.context.view_layer.update(); bpy.ops.object.select_all(action="DESELECT"); arm.select_set(True); ob.select_set(True); bpy.context.view_layer.objects.active = arm
    for a in [a for a in ob.data.attributes if a.name == "part"]: ob.data.attributes.remove(a)
    bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, object_types={"ARMATURE", "MESH"}, add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0,
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE", use_armature_deform_only=False, mesh_smooth_type="FACE", use_tspace=False, path_mode="STRIP")
    ob.data.transform(Matrix.Scale(0.01, 4)); arm.data.transform(Matrix.Scale(0.01, 4)); sc.unit_settings.scale_length = 1.0


# ================================================================================================ the gaits
def biped(d, v, T, duty, lift, heel, toe, bob, sway, lean, hip, twist, arm, x0=0.0, drop=0.0, nod=3.0, run=False, wide=0.0, extra=None):
    """two legs: contact of the left at 0, the right at a half"""
    half = v * T * duty / 2; ph = {"ll": 0.0, "lr": 0.5}

    def fn(u):
        c, s = math.cos(2 * PI * u), math.sin(2 * PI * u); mid = duty / 2; a = {}; top = duty / 2 if not run else (duty + 0.5) / 2
        a["pel"] = (0.02 * math.cos(4 * PI * (u - 0.1)), sway * math.cos(2 * PI * (u - mid)), -drop + bob * math.cos(4 * PI * (u - top))); a["pelr"] = (-hip * 0.6 * math.cos(2 * PI * (u - mid)), lean * 0.4, -hip * c); a["sp"] = (hip * 0.9 * math.cos(2 * PI * (u - mid - 0.03)), lean * 0.6 + nod * math.cos(4 * PI * (u - 0.09)), twist * math.cos(2 * PI * (u - 0.04)))
        a["nk"] = (0, -lean * 0.55 - nod * 0.7 * math.cos(4 * PI * (u - 0.13)), -twist * 0.55 * math.cos(2 * PI * (u - 0.06))); a["hd"] = (0, -lean * 0.25, 0)
        for k in ("ll", "lr"): w, h, _ = step(u, ph[k], duty, half, v, T, lift, heel, toe, x0); a[k + ".w"] = (w[0], wide * (1 if k == "ll" else -1), w[2]); a[k + ".h"] = (h,)
        for k, y in (("al", 1), ("ar", -1)):
            g = arm[k]; L = next(L for L in d.limbs if L.key == k); q = -y * math.cos(2 * PI * (u - g[3])); a[k + ".b"] = tuple(np.array((g[0] * q, g[1] * q, g[2] * q * q)) + np.array(g[4] if len(g) > 4 else (0, 0, 0)) + (0 if k + ".b" in d.base else arr(L.home or L.rel)))
        if extra: extra(u, a)
        return over(d.base, a)
    return fn, dict(v=v, T=T, duty=duty, phase=ph)


def crawl(d, v, T, duty, ph, lift, heel, toe, bob, body, x0=None, beat=2, extra=None):
    """four or six legs: their contacts by `ph`; body(u) -> the trunk's own swing"""
    half = v * T * duty / 2

    def fn(u):
        a = body(u)
        for k, p in ph.items(): w, h, _ = step(u, p, duty, half, v, T, lift if not isinstance(lift, dict) else lift[k], heel, toe, (x0 or {}).get(k, 0)); a[k + ".w"] = w; a[k + ".h"] = (h,)
        if extra: extra(u, a)
        return over(d.base, a)
    return fn, dict(v=v, T=T, duty=duty, phase=ph)

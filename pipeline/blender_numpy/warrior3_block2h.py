"""The two-handed guard (the list of 2026-12-05, docs/improvements24.txt: "the player should be able to block with two handed
swords like they can with the shield with a stance"; docs/improvements24_plan.md, PR 3). tripo_build.py's clip maker for the
two heroes who wield a two-handed sword: Warrior3 (SK_JRPG_Warrior3) and the Warlock (SK_JRPG_DarkCaster). It adds Block2H
(two frames of one pose) to her clips.

The pose: the hilt in both hands, the blade across her body rising to her left (about 45 degrees), the hands low in front of
her right side, the knees a little bent. Solved by weapon5_clips.solve2 (the blade's turn about itself that asks least of the
wrists, the left hand's own turn, the hilt moved where her arms clear her torso, head and each other).

The hilt is where the game holds the sword (so the left hand lands on the drawn sword, not on a sword of the clip's own):
  Warrior3  855's "twohand" grip: the hilt's line through her right palm point along the thumb's way leaning 25 degrees
            toward the forearm (weapon5_clips' "sword"); the grip point (20.8 cm toward the blade) is where her slash puts
            the left palm, so the right palm is near the pommel and the left goes a fist's span ABOVE it (toward the guard):
            below it there is no handle left
  Warlock   817's sword grip (her two-handed swords are held where her sword is: 855's mapped()): the blade along her
            reference pose's front square to the forearm, through the right palm point; the right palm is 10 cm from the
            guard, so the left goes a fist's span BELOW it (toward the pommel)
Measured and printed (BLOCK2H line, and <out_dir>/block2h.json): each palm's distance from the hilt's line (cm), the left
palm's place along it, each wrist's degrees past its comfortable range (weapon5_clips.COMFORT) and past its limits, the
elbows (weapon5_clips.elbows), the arms' nearest point outside her torso (weapon5_clips.clearance), the forearms' gap, the
blade's rise and its way across her, how far in front of her neck the blade's middle is. Previews (a cyan stand-in blade on
the right hand along the game's hilt, a magenta short bar along the left hand's own blade way: they must lie on each other):
<out_dir>/block2h_preview_<view>.png.
Blender: tripo_build.py -- "ai models/Warrior3.glb" <out_dir> SK_JRPG_Warrior3 Warrior3 165 <this file>
         tripo_build.py -- "ai models/Warlock.glb" <out_dir> SK_JRPG_DarkCaster DarkCaster 170 <this file> <jrpg_darkcaster/hair.json>"""
import json, math, os, sys
import bpy
from mathutils import Vector
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import caster_clips as C
import darkcaster_clips as DC
import rogue_clips as R
import weapon5_clips as W5
D, F, U = C.D, C.F, C.U

# (twist, lean, knees, where the right hand goes (cm from the base of her neck: right, forward, up), the blade's way, the
# way its edge should rather lead (toward the foe))
BLADE = D("r", -0.55, 0.25, 0.80)        # (across her to her left, a little forward, rising; the solve's aim eases it for the
                                         # wrists: measured, Warrior3's rises 33 degrees, the Warlock's 43 (block2h.json))
EDGE = D("r", 0.25, 0.95, -0.15)
GUARD = {"Warrior3": (0, 3, 12, (6, 32, -32), BLADE, EDGE),
         "DarkCaster": (0, 3, 12, (2, 36, -26), BLADE, EDGE)}
CONE = 20.0               # (degrees the solve may turn the blade from BLADE)
# (the stance, in shares of her pelvis's rest height: the hips lower, the left foot forward and out, the right back: the feet
# set by two-bone solves (warrior3_block.ik_to) after the arms, which the hips' move carries with her body)
PELVIS_DOWN = 0.05
FRONT_FOOT = (0.13, -0.16)   # (x out to her left, y forward (-Y): the left foot)
BACK_FOOT = (-0.12, 0.17)
BLADE_LEN = {"Warrior3": (110.0, 8.0), "DarkCaster": (110.0, 26.0)}   # (the stand-in: its length past the palm, and behind it)


def hero_of():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    tag = argv[3] if len(argv) > 3 else ""
    if tag not in GUARD: raise RuntimeError(f"warrior3_block2h: no guard for the tag {tag!r} (Warrior3 or DarkCaster)")
    return tag, (argv[1] if len(argv) > 1 else os.getcwd())


def game_hilt(arm, ctx, tag):
    """the right hand's hilt way and edge in the hand bone's frame, as the game's grip holds the sword"""
    if tag == "Warrior3": return                                   # (weapon5_clips.frames' "sword": 855's twohand grip)
    B = arm.data.bones; h0 = B["hand_r"].matrix_local.to_quaternion()
    fore = (B["hand_r"].head_local - B["lowerarm_r"].head_local).normalized()
    blade = (F - fore * F.dot(fore)).normalized()                  # (817: her reference pose's front square to the forearm)
    along = (B["middle_01_r"].head_local - B["hand_r"].head_local).normalized()
    edge = (along - blade * along.dot(blade)).normalized()
    L = ctx["arms"]["r"]["local"]; L["sword"] = h0.inverted() @ blade; L["edge"] = h0.inverted() @ edge


def palms(arm, ctx):
    P = arm.pose.bones
    pr = P["hand_r"].head + P["hand_r"].matrix.to_quaternion() @ ctx["arms"]["r"]["palm_pt"]
    pl = P["hand_l"].head + P["hand_l"].matrix.to_quaternion() @ ctx["arms"]["l"]["palm_pt"]
    b = (P["hand_r"].matrix.to_quaternion() @ ctx["arms"]["r"]["local"]["front"]).normalized()
    bl = (P["hand_l"].matrix.to_quaternion() @ ctx["arms"]["l"]["local"]["front"]).normalized()
    return pr, pl, b, bl


def measure(arm, ctx, tag, spec):
    cm = ctx["cm"]; P = arm.pose.bones
    n0 = len(ctx.get("wrists", [])); R.apply(arm, spec, ctx); ws = ctx["wrists"][n0:]; del ctx["wrists"][n0:]
    pr, pl, b, bl = palms(arm, ctx)
    d = pl - pr; along = d.dot(b); off = (d - b * along).length / cm
    eb = W5.elbows(arm, ctx); short, out_d, _ = W5.clearance(arm, ctx)
    neck = P["neck_01"].head
    mid = pr + b * (BLADE_LEN[tag][0] * 0.5 * cm)
    res = {
        "right_palm_off_hilt_cm": 0.0,              # (the hilt's line is the right hand's grip: the game hangs the sword there)
        "left_palm_off_hilt_cm": round(off, 2),
        "left_palm_along_hilt_cm": round(along / cm, 2),     # (+: toward the blade)
        "left_hand_blade_vs_hilt_deg": round(math.degrees(bl.angle(b)), 1),
        "wrists": {s: {"flex_dev_twist": [round(x, 1) for x in w], "past_comfort_deg": round(W5.strain(w) - R.over(*w), 1), "past_limits_deg": round(R.over(*w), 1)} for s, w in ws},
        "elbows": {s: {"in_cm": round(eb[s][0], 1), "up_cm": round(eb[s][1], 1), "bend_deg": round(eb[s][2], 0)} for s in "rl"},
        "arms_nearest_outside_torso_cm": round(out_d, 2), "short_of_clear_cm": round(max(short, 0.0), 2),
        "forearms_gap_cm": round(W5.forearms_gap(arm, ctx), 2),
        "blade_rise_deg": round(math.degrees(math.asin(max(-1.0, min(1.0, b.dot(U))))), 1),
        "blade_way_out_fwd_up": [round(b.dot(C.OUT["r"]), 3), round(b.dot(F), 3), round(b.dot(U), 3)],
        "blade_mid_ahead_of_neck_cm": round((mid - neck).dot(F) / cm, 1),
        "right_palm_ahead_of_neck_cm": round((pr - neck).dot(F) / cm, 1),
    }
    return res


def preview(arm, ctx, tag, out):
    sc = bpy.context.scene
    me = next(o for o in sc.objects if o.type == 'MESH' and o.vertex_groups)
    Lr, Ll = ctx["arms"]["r"]["local"], ctx["arms"]["l"]["local"]
    ln, back = BLADE_LEN[tag]
    si = [W5.stand_in(arm, ctx, "r", Lr["front"], Lr["up"], ln, 4.0, (0.1, 0.9, 1.0, 1), back=back),
          W5.stand_in(arm, ctx, "l", Ll["front"], Ll["up"], 30.0, 2.0, (1.0, 0.2, 0.6, 1), back=4.0)]
    sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'
    sc.render.resolution_x, sc.render.resolution_y = 640, 800
    cam_d = bpy.data.cameras.new("rd_cam"); cam = bpy.data.objects.new("rd_cam", cam_d); sc.collection.objects.link(cam); sc.camera = cam
    zs = [(me.matrix_world @ v.co).z for v in me.data.vertices]; h = max(zs) - min(zs); mid = (max(zs) + min(zs)) / 2
    cam_d.type = 'ORTHO'; cam_d.ortho_scale = 1.3 * h
    shots = []
    w = arm.matrix_world
    for nm, dv in (("front", Vector((0, -1, 0))), ("side", Vector((-1, 0, 0))), ("three_quarter", Vector((-0.7, -0.7, 0.15)).normalized()), ("left", Vector((1, 0, 0)))):
        cam.location = Vector((w.translation.x, w.translation.y, mid)) + dv * 4.0 * h
        cam.rotation_euler = (-dv).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(out, f"block2h_preview_{nm}.png"); bpy.ops.render.render(write_still=True); shots.append(os.path.basename(sc.render.filepath))
    bpy.data.objects.remove(cam)
    for o in si: bpy.data.objects.remove(o, do_unlink=True)
    return shots


def stance(arm):
    """the hips lowered and the feet set apart on the floor, flat (the pose's arms kept as they are on her body); returns each
    foot's miss (cm of her 170)"""
    import warrior3_block as WB
    from mathutils import Matrix
    P = arm.pose.bones; B = arm.data.bones; L = B["pelvis"].head_local.z
    floor = min(B["foot_l"].head_local.z, B["foot_r"].head_local.z)
    pel = P["pelvis"]; pel.matrix = Matrix.Translation(Vector((0, 0, -PELVIS_DOWN * L))) @ pel.matrix; bpy.context.view_layer.update()
    res = {}
    for s, (fx, fy) in (("l", FRONT_FOOT), ("r", BACK_FOOT)):
        tgt = Vector((fx * L, fy * L, floor))
        knee = (P[f"thigh_{s}"].head + tgt) / 2 + Vector((0, -0.6 * L, 0.1 * L))
        res[s] = round(WB.ik_to(arm, f"foot_{s}", tgt, knee) / (R.model_height(bpy.context.scene) / 170.0), 2)
    for s in "lr":
        fb = P[f"foot_{s}"]; rest = B[f"foot_{s}"].matrix_local
        m = fb.matrix.copy(); fb.matrix = Matrix.Translation(m.to_translation()) @ rest.to_3x3().to_4x4(); bpy.context.view_layer.update()
    return res


def make_clips(arm, scene, clips):
    tag, out = hero_of()
    ctx = C.context(arm); DC.add_thumb_op(ctx, arm); ctx["cm"] = R.model_height(scene) / 170.0; R.arm_context(ctx, arm)
    W5.frames(ctx, arm); game_hilt(arm, ctx, tag); W5.use(ctx, "sword"); W5.torso_context(arm, scene, ctx)
    ctx["roll_scale_key"] = 0.05; ctx["wrist_comfort"] = W5.COMFORT; ctx["elbow_rules"] = W5.ELBOWS
    # (the fists' span on the hilt, measured on her mesh, twice (the second with the first's spacing); the left above the
    # right on Warrior3's grip (W5's left place is LEFT_ON_HILT toward the pommel: negative is toward the blade))
    W5.LEFT_ON_HILT = 7.5
    for _ in range(2):
        span, below_r, above_l = W5.fist_span(arm, scene, ctx); W5.LEFT_ON_HILT = round(span, 1)
    if tag == "Warrior3": W5.LEFT_ON_HILT = -W5.LEFT_ON_HILT
    prm = GUARD[tag]
    pose, e, spec, prm = W5.solve2(arm, ctx, prm, cone=CONE)
    res = {"hero": tag, "fist_span_cm": round(span, 1), "left_on_hilt_cm": W5.LEFT_ON_HILT,
           "right_hand_at_cm": [round(v, 1) for v in prm[3]], "left_turn_about_hilt_deg": W5.phi_of(prm)}
    res.update(measure(arm, ctx, tag, spec))
    n0 = len(ctx.get("wrists", [])); R.apply(arm, spec, ctx); del ctx.setdefault("wrists", [])[n0:]
    res["feet_miss_cm"] = stance(arm)
    # (the hands against the hilt again with the stance on (it moves only the hips and legs): the same numbers)
    pr, pl, b, _ = palms(arm, ctx); d = pl - pr
    res["left_palm_off_hilt_cm_in_stance"] = round((d - b * d.dot(b)).length / ctx["cm"], 2)
    fr ={pb.name: pb.matrix_basis.decompose() for pb in arm.pose.bones}
    os.makedirs(out, exist_ok=True)
    try: res["previews"] = preview(arm, ctx, tag, out)
    except Exception as ex: res["preview_error"] = str(ex)
    json.dump(res, open(os.path.join(out, "block2h.json"), "w"), indent=1)
    print("BLOCK2H", json.dumps(res))
    for pb in arm.pose.bones: pb.matrix_basis.identity()
    bpy.context.view_layer.update()
    return {"Block2H": [fr, fr]}

"""dino32_acts.py: how each dinosaur moves: the numbers dino32_move.py's Maker makes its clips from (dino32.py stage=move).
Lengths in hip heights, turns in degrees: nose down +, to its left +, tail down +. A clip that strikes gives its weapon and the frame it lands."""
import numpy as np
from dino32_move import turn, key, sm, app

W = lambda *b: dict(bones=list(b))
TG = lambda *t: dict(tags=list(t))


def lift(leg, f0, f1, f2, dx, up, dy=0.0, pit=(0, 0), meta=26, follow=False):
    """for `free`: a foot raised from f0, held at its height by f1 and put down (hard) at f2 where it stood"""
    def fn(M, P, feet, x):
        f = feet[leg]; h = M.h; w = np.where(x < f1, sm((x - f0) / (f1 - f0)), 1 - np.clip((x - f1) / (f2 - f1), 0, 1) ** 1.7); w = np.clip(w, 0, 1)
        if follow:                                                     # carried up with the shoulder as the body rears
            l = M.rig.legs[leg]; G, q = M.rig.fk(P); i = l["ip"]; f["ball"] = f["ball"] + (q[i] + app(G[i], l["rest"][0] - M.rig.H[i]) - l["rest"][0]) * w[:, None]
        f["ball"] = f["ball"] + np.stack([dx * h * w, dy * h * w, up * h * w], 1); on = (x > f0) & (x < f2); p = key(P.F, [(0, 0), (f0, 0), (f1, pit[0]), (f2 - 1, pit[1]), (f2, 0), (P.F, 0)]); l = M.rig.legs[leg]; f["ball"][:, 2] += np.where(on, l["toe"] * 0.92 * np.sin(np.radians(np.maximum(p, 0))) * 1.0, 0); f["foot"] = f["foot"] @ turn(p); f["meta"] = f["meta"] + meta * w; P.moves[leg] |= on
    return fn


def several(*fs):
    def fn(M, P, feet, x):
        for f in fs: f(M, P, feet, x)
    return fn


def path(leg, rows, pit=None, meta=None):
    """for `free`: a foot led through (frame, dx, dy, dz) and back"""
    def fn(M, P, feet, x):
        f = feet[leg]; h = M.h; f["ball"] = f["ball"] + np.stack([key(P.F, [(r[0], r[i]) for r in rows]) * h for i in (1, 2, 3)], 1); P.moves[leg] |= (x > rows[0][0]) & (x < rows[-1][0])
        if pit: q = key(P.F, pit); f["foot"] = f["foot"] @ turn(q); f["ball"][:, 2] += M.rig.legs[leg]["toe"] * 0.92 * np.sin(np.radians(np.maximum(q, 0))) + M.rig.legs[leg]["toe"] * 0.45 * np.sin(np.radians(np.maximum(-q, 0)))
        if meta: f["meta"] = f["meta"] + key(P.F, meta)
    return fn


def flinch(N=18, k=1.0, **more):
    keys = {"px": [(4, -0.055 * k), (N, 0)], "pz": [(5, -0.035 * k), (N, 0)], "pr": [(4, 3 * k), (N, 0)], "sw": [(4, -7 * k), (N, 0)], "np": [(4, -11 * k), (9, 5 * k), (N, 0)], "nw": [(4, 15 * k), (N, 0)], "hw": [(5, 11 * k), (N, 0)], "hp": [(4, -9 * k), (9, 7 * k), (N, 0)], "hr": [(4, 9 * k), (N, 0)], "jaw": [(4, 19), (11, 6), (N, 0)], "tw": [(5, 16 * k), (11, -8 * k), (N, 0)], "tp": [(5, -9 * k), (N, 0)]}; keys.update(more); return lambda M: M.act(N, keys)


def call(N=72, up=16, jaw=20, crouch=-0.03, sp=-4, shake=1.4, hold=(16, 48), jawk=None, nc=0, **more):
    """the call or the roar: a breath drawn, the head thrown up (or out), the jaw wide and trembling"""
    a, b = hold
    def fn(M):
        x = np.arange(N + 1.0); keys = {"pz": [(8, 0.01), (a, crouch), (b, crouch), (N, 0)], "px": [(8, -0.03), (a, 0.04), (b, 0.04), (N, 0)], "sp": [(8, 2), (a, sp), (b, sp), (N, 0)], "np": [(8, 7), (a, -up), ((a + b) / 2, -up * 1.15), (b, -up * 0.8), (N, 0)], "hp": [(8, 9), (a, -up * 0.7), (b, -up * 0.6), (N, 0)], "nc": [(a, nc), (b, nc), (N, 0)], "jaw": jawk or [(7, 2), (a, jaw), (a + 5, jaw * 0.86), ((a + b) / 2, jaw * 1.05), (b, jaw * 0.8), (b + 10, 3), (N, 0)], "tp": [(a, -7), (b, -5), (N, 0)], "tw": [(a, 9), (b, -9), (N, 0)]}; keys.update(more)
        for k, amp, fq in (("jaw", shake, 0.31), ("hp", shake * 0.5, 0.23), ("hw", shake * 1.6, 0.11)): r = keys.get(k, []); v = key(N + 1, [(0, 0)] + r if r else [(0, 0)]); e = np.clip((x - a) / 5, 0, 1) * np.clip((b - x) / 7, 0, 1); v = v + amp * e * np.sin(2 * np.pi * fq * x); keys[k] = [(i, float(v[i])) for i in range(N + 1)]
        return M.act(N, keys)
    return fn


def bite(N=30, hit=13, reach=0.24, np_=(-10, 16), hp_=(-12, 8), jaw=34, step="leg_r", pz=(0.02, -0.07), pp=6, dx=0.26, nw=0, nc=(0, 0), extra=None, w=None):
    """drawn back, the jaw thrown open on the way in, shut on the frame it lands; one step into it and back"""
    b = max(5, int(hit * 0.55)); k = {"px": [(b, -0.07), (hit, reach), (hit + 5, reach * 0.8), (N, 0)], "pz": [(b, pz[0]), (hit, pz[1]), (N, 0)], "pp": [(b, -pp * 0.5), (hit, pp), (N, 0)], "np": [(b, np_[0]), (hit, np_[1]), (hit + 6, np_[1] * 0.4), (N, 0)], "nc": [(b, nc[0]), (hit, nc[1]), (N, 0)], "hp": [(b, hp_[0]), (hit, hp_[1]), (hit + 4, hp_[1] * 1.3), (N, 0)], "jaw": [(b, jaw * 0.55), (hit - 3, jaw), (hit, 3), (hit + 6, 0), (N, 0)], "nw": [(b, nw * -0.6), (hit, nw), (N, 0)], "hr": [(hit, 0), (hit + 4, 11), (hit + 9, -7), (N, 0)], "hw": [(hit + 2, 0), (hit + 5, 9), (hit + 9, -8), (N, 0)], "tp": [(b, 5), (hit, -9), (N, 0)], "ap": [(b, 14), (hit, -10), (N, 0)]}; k.update(extra or {}); m = (hit + N) // 2 + 2
    st = [(step, b, hit, dx, 0, 0.09), (step, m - 1, min(N - 1, m + 8), -dx, 0, 0.07)] if step else []
    return lambda M: M.act(N, k, st, hit=hit, weapon=w or W("head", "jaw"))


def tail(N=42, hit=21, back=-46, out=86, side=1, pw=18, tp=(-8, 4), steps=(), lagk=1.5, w=None, sw=0.5, extra=None):
    """the tail drawn to one side and lashed to the other, the hips thrown into it, the head turned to see. side: +1 it lands on its left"""
    s = -side; b = int(hit * 0.52); k = {"tw": [(b, s * back), (hit, s * out), (hit + 6, s * out * 0.75), (N, 0)], "tp": [(b, tp[0]), (hit, tp[1]), (N, 0)], "pw": [(b, -s * pw * -0.45), (hit, -s * -pw), (hit + 6, s * pw * 0.7), (N, 0)], "sw": [(b, s * pw * 0.2), (hit, -s * pw * sw), (N, 0)], "nw": [(b, -s * 6), (hit, -s * 26), (hit + 7, -s * 18), (N, 0)], "hw": [(hit, -s * 18), (hit + 7, -s * 12), (N, 0)], "pz": [(b, -0.03), (hit, -0.045), (N, 0)], "pr": [(b, -s * 2), (hit, s * 4), (N, 0)], "jaw": [(hit, 14), (N, 0)]}; k.update(extra or {}); return lambda M: M.act(N, k, steps, hit=hit, weapon=w or W("tail_04", "tail_05", "tail_06"), tl=lagk)


def claw(N=30, hit=13, reach=0.18, ap=(38, -52), fp=(-24, 34), aw=(24, -14), step="leg_r", dx=0.22, both=True, pp=(-6, 8), jaw=20, extra=None):
    """the arms drawn back and open, brought forward and in"""
    b = int(hit * 0.55); k = {"px": [(b, -0.05), (hit, reach), (hit + 5, reach * 0.8), (N, 0)], "pz": [(b, 0.02), (hit, -0.05), (N, 0)], "pp": [(b, pp[0]), (hit, pp[1]), (N, 0)], "np": [(b, -9), (hit, -12), (N, 0)], "hp": [(b, 6), (hit, 8), (N, 0)], "jaw": [(b, jaw), (hit, jaw * 0.8), (N, 0)], "tp": [(hit, -8), (N, 0)], "sw": [(b, 9 if not both else 0), (hit, -10 if not both else 0), (N, 0)]}
    for q, v in (("ap", ap), ("fp", fp), ("aw", aw)):
        for sd in "lr":
            m = 1.0 if both or sd == "r" else 0.25; k[q + "_" + sd] = [(b, v[0] * m), (hit, v[1] * m), (hit + 4, v[1] * 0.7 * m), (N, 0)]
    k.update(extra or {}); m = (hit + N) // 2 + 2; st = [(step, b, hit, dx, 0, 0.09), (step, m - 1, min(N - 1, m + 8), -dx, 0, 0.07)] if step else []; return lambda M: M.act(N, k, st, hit=hit, weapon=W("hand_l", "hand_r") if both else W("hand_r"))


def anim_of(A):
    n = A.name
    if n == "Triceratops": return dict(
        gape=3, walk=dict(fr=0.16, duty=0.66, lift=0.10, front=0.27, tw=12, nod=2.2), run=dict(fr=1.15, duty=0.42, lift=0.15, front=0.44, bob=0.03, tw=9, nod=3.2, sway=0.015, pyw=3.5, droop=60, jaw=5, np=6, hp=2),
        idle=dict(look=11, tw=16), graze=dict(way=dict(np=30, hp=8, sp=13, pp=6, pz=-0.04), z=0.05, sweep=8), death=dict(roll=74, throw=0.55, limp=dict(np=6, hp=-4, sr=-10, hr=-46)),
        acts=dict(Attack1=lambda M: M.act(38, dict(px=[(10, -0.12), (17, 0.26), (22, 0.20), (38, 0)], pz=[(10, -0.05), (17, -0.04), (38, 0)], pp=[(10, 3), (17, -2), (38, 0)], sp=[(10, 7), (17, 0), (22, -4), (38, 0)], np=[(10, 13), (17, 4), (22, -16), (28, -10), (38, 0)], hp=[(10, 14), (17, 9), (22, -16), (28, -8), (38, 0)], jaw=[(10, 2), (18, 9), (38, 0)], tp=[(10, 6), (18, -10), (38, 0)]), [("front_l", 9, 15, 0.24, 0, 0.09), ("front_r", 11, 17, 0.20, 0, 0.07), ("rear_l", 12, 18, 0.12, 0, 0.05), ("front_r", 24, 30, -0.20, 0, 0.06), ("front_l", 28, 34, -0.24, 0, 0.06), ("rear_l", 30, 36, -0.12, 0, 0.05)], hit=18, weapon=TG("horn")),
                  Attack2=lambda M: M.act(36, dict(px=[(9, -0.05), (16, 0.12), (36, 0)], py=[(9, -0.04), (16, 0.06), (36, 0)], pz=[(9, -0.04), (16, -0.03), (36, 0)], sw=[(9, -14), (16, 16), (21, 13), (36, 0)], sp=[(9, 6), (16, 2), (36, 0)], np=[(9, 16), (16, 2), (21, -8), (36, 0)], nw=[(9, -22), (16, 24), (21, 18), (36, 0)], hw=[(9, -20), (16, 28), (21, 22), (36, 0)], hp=[(9, 18), (16, 4), (21, -8), (36, 0)], hr=[(9, 12), (16, -16), (22, -10), (36, 0)], tw=[(9, -14), (16, 22), (36, 0)], jaw=[(16, 7), (36, 0)]), [("front_l", 8, 14, 0.10, 0.08, 0.07), ("front_l", 24, 31, -0.10, -0.08, 0.05)], hit=16, weapon=TG("horn")), Call=call(72, 15, 19), Hit=flinch()))
    if n == "Stegosaurus":
        st = [("rear_l", 5, 11, 0.0, 0.07, 0.05), ("rear_l", 30, 37, 0.0, -0.07, 0.05)]; sp = TG("spike")
        return dict(gape=3.5, walk=dict(fr=0.15, duty=0.67, lift=0.09, front=0.27, tw=15, nod=2.4), run=dict(fr=0.8, duty=0.45, lift=0.13, front=0.46, tw=12, nod=3, sway=0.015, pyw=3.5, jaw=5), idle=dict(look=14, tw=22), graze=dict(way=dict(np=40, hp=-20, sp=12, pp=4), z=0.05, sweep=11), death=dict(roll=68, throw=0.5, limp=dict(np=8, hp=6)),
                    acts=dict(Attack1=tail(42, 21, -44, 82, 1, 16, (-14, 2), st, w=sp), Attack2=tail(44, 22, -40, 74, -1, 14, (-34, 8), [("rear_r", 5, 11, 0.0, 0.07, 0.05), ("rear_r", 31, 38, 0.0, -0.07, 0.05)], w=sp), Call=call(66, 14, 19, sp=-3), Hit=flinch()))
    if n == "Ankylosaurus":
        cl = dict(behind=-290.0); st = [("rear_l", 5, 11, 0.0, 0.09, 0.05), ("rear_l", 30, 37, 0.0, -0.09, 0.05)]
        return dict(gape=3.5, walk=dict(fr=0.16, duty=0.68, lift=0.11, front=0.27, tw=13, nod=2.0, stride=1.5), run=dict(fr=0.9, duty=0.45, lift=0.15, front=0.46, tw=10, nod=2.6, sway=0.015, pyw=4, jaw=5, stride=2.0), idle=dict(look=12, tw=20), graze=dict(way=dict(np=32, hp=-10, sp=12, pp=4), z=0.04, sweep=9), death=dict(roll=13, throw=0.12, splay=52, fwd=-0.05, legs=dict(rear_under=(24, -30, 20, 14, 40), rear_over=(20, -26, 16, 14, 66), front_under=(-22, 10, 14, 10, 44), front_over=(-26, 12, 14, 10, 68)), limp=dict(np=6, hp=2, hw=14, nw=10, tw=26)),
                    acts=dict(Attack1=tail(42, 20, -42, 88, 1, 18, (-7, 1), st, 1.1, cl, extra=dict(pz=[(10, -0.06), (20, -0.10), (42, 0)])), Attack2=tail(46, 23, -30, 70, -1, 14, (-26, 6), [("rear_r", 5, 11, 0.0, 0.09, 0.05), ("rear_r", 32, 39, 0.0, -0.09, 0.05)], 1.1, cl), Call=call(66, 13, 19, sp=-2), Hit=flinch()))
    if n == "Parasaurolophus":
        rear = several(lift("front_l", 7, 18, 26, 0.10, 0.12, meta=50, follow=True), lift("front_r", 8, 19, 27, 0.14, 0.17, meta=50, follow=True))
        return dict(gape=3, walk=dict(fr=0.18, duty=0.64, lift=0.10, front=0.28, tw=12, nod=2.6), run=dict(fr=1.9, duty=0.34, lift=0.20, biped=True, bob=0.03, tw=8, nod=3, lean=-9, np=2, hp=5, droop=62, sway=0.02, jaw=4, tp=-4, tk=(46, -84, 40)), idle=dict(look=15, tw=16), graze=dict(way=dict(np=42, hp=16, sp=10, pp=5, pz=-0.02), z=0.02, sweep=12), death=dict(roll=82, throw=0.55, limp=dict(np=14, hp=8)),
                    acts=dict(Attack1=tail(42, 21, -40, 80, 1, 18, (-6, 2), [("rear_l", 5, 11, 0.0, 0.07, 0.05), ("rear_l", 30, 37, 0.0, -0.07, 0.05)]), Attack2=lambda M: M.act(46, dict(px=[(8, -0.02), (18, -0.10), (27, 0.03), (46, 0)], pz=[(8, -0.05), (18, 0.0), (27, -0.05), (46, 0)], pp=[(8, 3), (18, -22), (27, 2), (46, 0)], sp=[(8, 3), (18, -8), (27, 3), (46, 0)], np=[(8, 8), (18, -4), (27, 12), (46, 0)], hp=[(8, 6), (18, 18), (27, 2), (46, 0)], tp=[(8, 2), (18, -16), (27, 0), (46, 0)], jaw=[(18, 16), (28, 5), (46, 0)]), hit=26, weapon=W("hand_l", "hand_r"), free=rear), Call=call(90, 20, 17, hold=(20, 66), nc=0), Hit=flinch()))
    if n == "Gallimimus":
        kick = path("leg_r", [(5, 0, 0, 0), (10, 0.02, 0.02, 0.20), (14, 0.68, 0.02, 0.24), (18, 0.38, 0.02, 0.14), (26, 0, 0, 0)], [(5, 0), (10, 30), (14, -58), (18, -10), (26, 0)], [(5, 0), (10, 44), (14, -4), (18, 14), (26, 0)])
        return dict(gape=4, base=dict(), walk=dict(fr=0.24, duty=0.60, lift=0.10, tw=6, nod=5, narrow=0.5, sway=0.02), run=dict(fr=3.4, duty=0.30, lift=0.19, reach=0.78, tight=0.99, tw=4, nod=3, narrow=0.45, sway=0.01, bob=0.035, lean=4, np=10, hp=-10, droop=70, fold=78, tp=-3, ap=14, fp=-20), idle=dict(look=26, tw=10, breath=4), graze=dict(way=dict(np=78, nc=10, hp=-34, pp=18, pz=-0.10), z=0.02, sweep=14, amp=1.8), death=dict(N=66, roll=86, throw=0.5, limp=dict(np=30, hp=14)),
                    acts=dict(Attack1=bite(24, 10, 0.16, (-34, 46), (10, -10), 22, nc=(20, -10), pz=(0.0, -0.06), dx=0.22), Attack2=lambda M: M.act(30, dict(px=[(8, -0.07), (14, 0.02), (30, 0)], pz=[(8, -0.03), (14, 0.02), (30, 0)], pp=[(8, -6), (14, -18), (30, 0)], np=[(8, -8), (14, 8), (30, 0)], hp=[(14, 8), (30, 0)], py=[(5, 0.05), (18, 0.05), (30, 0)], tp=[(14, -6), (30, 0)], jaw=[(14, 16), (30, 0)], ap=[(14, 22), (30, 0)]), hit=14, weapon=W("foot_r"), free=kick), Call=call(48, 22, 24, hold=(12, 32), nc=0), Hit=flinch(16, 1.2)))
    if n == "Brachiosaurus":
        rear = several(lift("front_l", 14, 34, 44, 0.03, 0.05, meta=30, follow=True), lift("front_r", 16, 35, 45, 0.05, 0.08, meta=30, follow=True))
        return dict(gape=5, walk=dict(fr=0.042, duty=0.70, lift=0.06, reach=0.44, tight=0.988, roll=0.55, front=0.27, tw=12, nod=1.2, bob=0.012, sway=0.02, prl=1.8, pyw=2.5, droop=30, fold=36), idle=dict(N=210, look=11, tw=14, breath=3, pz=-0.008), graze=dict(solve=False, N=210, way=dict(np=16, nc=-26, hp=8), sweep=13, amp=1.0, tw=12), death=dict(N=120, roll=66, throw=0.5, t0=0.22, t1=0.76, limp=dict(np=18, hp=10)),
                    acts=dict(Attack1=lambda M: M.act(78, dict(px=[(14, 0.0), (34, -0.07), (45, 0.03), (78, 0)], pz=[(14, -0.03), (34, -0.03), (45, -0.03), (78, 0)], pp=[(14, 1), (34, -7), (45, 2), (78, 0)], sp=[(14, 2), (34, -7), (45, 2), (78, 0)], np=[(14, 6), (36, -4), (48, 16), (78, 0)], hp=[(34, 8), (48, 10), (78, 0)], jaw=[(34, 12), (48, 5), (78, 0)], tp=[(14, 0), (34, -6), (46, 2), (78, 0)]), hit=44, weapon=W("hand_l", "hand_r"), free=rear, tl=2.5), Attack2=tail(66, 32, -36, 84, 1, 11, (-5, 2), [("rear_l", 8, 17, 0.0, 0.05, 0.04), ("rear_l", 46, 57, 0.0, -0.05, 0.04)], 2.2), Call=call(105, 13, 20, hold=(26, 76), sp=-2, crouch=-0.01), Hit=flinch(27, 0.7)))
    hw = lambda fr, d, **k: dict(dict(fr=fr, duty=d, lift=0.10, tw=9, nod=2.4, narrow=0.55, sway=0.03, pyw=5), **k); hr = lambda fr, d, **k: dict(dict(fr=fr, duty=d, lift=0.20, tw=6, nod=2.6, narrow=0.4, sway=0.012, pyw=5, bob=0.03, lean=4, droop=62, fold=70, np=5, hp=-6, jaw=9, pant=2, tp=-2), **k)
    if n == "Tyrannosaurus":
        return dict(gape=13, walk=hw(0.20, 0.61, jaw=2), run=hr(1.5, 0.36, lift=0.17), idle=dict(look=15, tw=13), death=dict(N=84, roll=80, throw=0.5, limp=dict(np=12, hp=8)),
                    acts=dict(Attack1=bite(34, 15, 0.26, (-14, 20), (-14, 8), 36, dx=0.28), Attack2=tail(42, 21, -34, 74, 1, 26, (-4, 6), [("leg_l", 6, 13, -0.08, 0.05, 0.07), ("leg_l", 28, 36, 0.08, -0.05, 0.06)]), Attack3=lambda M: M.act(42, dict(py=[(8, 0.10), (24, 0.08), (42, 0)], pz=[(8, -0.02), (15, 0.01), (22, -0.08), (42, 0)], pp=[(15, -8), (22, 6), (42, 0)], px=[(15, -0.03), (22, 0.10), (42, 0)], np=[(15, -6), (22, 14), (42, 0)], hp=[(15, 10), (22, 10), (42, 0)], jaw=[(15, 26), (24, 12), (42, 0)], tp=[(15, 4), (22, -7), (42, 0)]), hit=22, weapon=W("foot_r"), free=path("leg_r", [(6, 0, 0, 0), (15, 0.22, 0, 0.36), (22, 0.32, 0, 0.0), (29, 0.32, 0, 0.0), (33, 0.16, 0, 0.08), (39, 0, 0, 0)], [(6, 0), (11, 32), (18, -12), (22, 0), (30, 0), (34, 24), (39, 0)], [(6, 0), (14, 36), (22, -6), (29, -4), (33, 24), (39, 0)])), Roar=call(96, 14, 33, crouch=-0.05, hold=(20, 68), sp=2, shake=2.0, pp=[(8, 3), (20, 5), (68, 5), (96, 0)]), Hit=flinch(20, 0.9)))
    if n == "Allosaurus":
        return dict(gape=13, walk=hw(0.22, 0.60), run=hr(2.0, 0.34), idle=dict(look=18, tw=14), death=dict(N=78, roll=82, throw=0.5, limp=dict(np=14, hp=8)),
                    acts=dict(Attack1=bite(30, 13, 0.28, (-16, 22), (-20, 14), 42, dx=0.30), Attack2=tail(40, 20, -36, 76, 1, 28, (-4, 6), [("leg_l", 6, 12, -0.08, 0.05, 0.07), ("leg_l", 27, 34, 0.08, -0.05, 0.06)]), Attack3=claw(30, 13), Roar=call(84, 17, 33, hold=(17, 58), sp=1, shake=2.0, crouch=-0.04), Hit=flinch(19)))
    if n == "Dilophosaurus":
        return dict(gape=13, walk=hw(0.24, 0.60, nod=3), run=hr(2.4, 0.32, lift=0.22), idle=dict(look=22, tw=14, breath=4), death=dict(N=72, roll=84, throw=0.5, limp=dict(np=20, hp=8)),
                    acts=dict(Attack1=bite(27, 11, 0.28, (-20, 26), (-10, 4), 36, dx=0.30), Attack2=claw(28, 12, both=False, ap=(46, -58)), Attack3=tail(38, 19, -36, 78, 1, 30, (-4, 6), [("leg_l", 5, 11, -0.08, 0.05, 0.07), ("leg_l", 25, 32, 0.08, -0.05, 0.06)]), Roar=call(72, 20, 32, hold=(15, 50), sp=0, shake=2.4, crouch=-0.03), Hit=flinch(18)))
    if n == "Spinosaurus":
        return dict(gape=13, walk=hw(0.19, 0.61, pyw=4), run=hr(1.3, 0.38, lift=0.16, pyw=4), idle=dict(look=16, tw=15), death=dict(N=84, roll=76, throw=0.5, limp=dict(np=12, hp=8)),
                    acts=dict(Attack1=bite(34, 15, 0.26, (-16, 20), (-10, 6), 34, dx=0.28), Attack2=claw(34, 15, both=False, ap=(40, -56), fp=(-20, 40)), Attack3=tail(46, 23, -34, 72, 1, 24, (-3, 5), [("leg_l", 6, 13, -0.08, 0.05, 0.07), ("leg_l", 31, 39, 0.08, -0.05, 0.06)]), Roar=call(93, 16, 33, hold=(20, 64), sp=1, shake=1.8, crouch=-0.04), Hit=flinch(20, 0.9)))
    if n == "Velociraptor":
        jump = several(path("leg_l", [(5, 0, 0, 0), (9, 0.20, 0, 0.30), (13, 0.62, 0.0, 0.40), (18, 0.42, 0, 0.12), (21, 0.30, 0, 0.0), (25, 0.30, 0, 0.0), (28, 0.14, 0, 0.09), (32, 0, 0, 0)], [(5, 0), (9, 40), (13, -50), (18, -10), (21, 0), (25, 0), (28, 26), (32, 0)], [(5, 0), (9, 40), (13, -14), (18, 4), (21, 0)]), path("leg_r", [(6, 0, 0, 0), (10, 0.14, 0, 0.26), (14, 0.56, 0.0, 0.36), (18, 0.36, 0, 0.10), (20, 0.24, 0, 0.0), (27, 0.24, 0, 0.0), (30, 0.12, 0, 0.09), (34, 0, 0, 0)], [(6, 0), (10, 40), (14, -50), (18, -10), (20, 0), (27, 0), (30, 26), (34, 0)], [(6, 0), (10, 40), (14, -14), (18, 4), (20, 0)]))
        return dict(gape=13, walk=hw(0.26, 0.59, nod=4, tw=5), run=hr(3.6, 0.28, lift=0.28, tw=4, fold=80, ap=10), idle=dict(look=28, tw=8, breath=5), death=dict(N=60, roll=84, throw=0.5, limp=dict(np=20, hp=8)),
                    acts=dict(Attack1=bite(24, 10, 0.30, (-22, 28), (-10, 6), 38, dx=0.32), Attack2=lambda M: M.act(36, dict(px=[(5, -0.06), (13, 0.32), (20, 0.28), (26, 0.25), (36, 0)], pz=[(5, -0.13), (12, 0.30), (20, -0.12), (36, 0)], pp=[(5, 6), (13, -26), (20, 4), (36, 0)], np=[(5, 4), (13, 20), (20, 4), (36, 0)], hp=[(13, 14), (36, 0)], jaw=[(9, 26), (20, 14), (36, 0)], tp=[(5, -6), (13, -20), (20, 4), (36, 0)], ap=[(5, 26), (13, -34), (20, 6), (36, 0)], aw=[(9, 30), (20, 10), (36, 0)]), hit=13, weapon=W("foot_l", "foot_r"), free=jump), Attack3=claw(26, 11, ap=(40, -60)), Roar=call(54, 22, 34, hold=(12, 36), sp=-2, shake=2.6, crouch=-0.05, aw=[(12, 26), (36, 26), (54, 0)]), Hit=flinch(16, 1.2)))
    if n == "Compsognathus":
        return dict(gape=13, walk=hw(0.28, 0.58, nod=6, tw=7), run=hr(4.2, 0.28, lift=0.30, tw=5, fold=80), idle=dict(N=120, look=32, tw=12, breath=5), death=dict(N=48, roll=84, throw=0.5, limp=dict(np=24, hp=8)),
                    acts=dict(Attack1=bite(21, 9, 0.34, (-26, 30), (-8, 6), 40, dx=0.36), Attack2=lambda M: M.act(30, dict(px=[(5, -0.08), (12, 0.42), (17, 0.34), (22, 0.30), (30, 0)], pz=[(5, -0.08), (11, 0.42), (17, -0.10), (30, 0)], pp=[(5, 2), (11, -14), (17, 4), (30, 0)], np=[(5, -10), (12, 24), (17, 8), (30, 0)], hp=[(5, -8), (12, 6), (30, 0)], jaw=[(9, 40), (12, 3), (30, 0)], tp=[(5, -6), (12, -14), (30, 0)]), hit=12, weapon=W("head", "jaw"), free=several(*[path(l, [(4 + d, 0, 0, 0), (11, 0.30, 0, 0.42), (17 - d, 0.30, 0, 0.0), (21 + 3 * d, 0.30, 0, 0.0), (24 + 2 * d, 0.14, 0, 0.09), (26 + 3 * d, 0, 0, 0)], [(4 + d, 0), (9, 44), (15, -8), (17 - d, 0), (21 + 3 * d, 0), (23 + 3 * d, 26), (26 + 3 * d, 0)], [(4 + d, 0), (9, 30), (17, 0)]) for l, d in (("leg_l", 0), ("leg_r", 1))])), Roar=call(42, 24, 34, hold=(10, 28), sp=-2, shake=3, crouch=-0.04), Hit=flinch(15, 1.3)))
    if n == "Pteranodon":
        import dino32_wings as Wg; return Wg.anim(A)
    raise KeyError(n)

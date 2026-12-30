"""dino34_acts.py: how dino34.py's animals move: a kind's `acts` (dinos34.json) names one of SETS, numbers for dino32_move.py's Maker as dino32_acts.py's are
(hip heights, degrees); a kind's `move` lays its own over them. A clip that dino32_out's limits refuse is made again softer (Mover.soft) before it is given up."""
import math
import numpy as np
import dino32_move as M
from dino32_acts import W, TG, lift, several, path, flinch, call, bite, tail, claw
from dino32_move import key


class Mover(M.Maker):
    """dino32's Maker whose single acts can be made gentler: soft 1 as given, less: every turn, shift and step smaller"""
    soft = 1.0

    def knee(self, P, leg): return -1.0 if self.A.p.get("sprawl") else super().knee(P, leg)      # (a lizard's knees stand beside its hips)
    def knee_up(self, P, leg): return 0.0 if self.A.p.get("sprawl") else super().knee_up(P, leg)

    def act(self, N, keys, steps=(), hit=None, weapon=None, free=None, **kw):
        s = self.soft; k = {q: [(f, v * (1 if q == "jaw" else s)) for f, v in r] for q, r in keys.items()}; st = [(a, b, c, dx * s, dy * s, up) for a, b, c, dx, dy, up in steps]; fr = free
        if free and s < 1:
            def fr(m, P, feet, x):
                b0 = {i: f["ball"].copy() for i, f in feet.items()}; free(m, P, feet, x)
                for i, f in feet.items(): f["ball"] = b0[i] + (f["ball"] - b0[i]) * [s, s, 0.5 + 0.5 * s]
        return super().act(N, k, st, hit=hit, weapon=weapon, free=fr, **kw)

    def graze(self, *a, **k):
        """down to the ground if the neck reaches it, else among the shrubs at the height it does reach"""
        g = self.a["graze"]
        if g.get("solve", True) and not a:
            q, z = self.low_mouth(g.get("z", 0.02) * self.h, g["way"])
            if z > (g.get("z", 0.02) + 0.10) * self.h: self.a["graze"] = dict(g, solve=False)
        P = super().graze(*a, **k); self.a["graze"] = g; return P


def look(N=120, up=10, side=34):
    """a hunter's or a watcher's: the head raised, turned one way, held, turned the other"""
    return lambda m: m.act(N, {q: [(round(N * f), v) for f, v in r] + [(N, 0)] for q, r in dict(np=[(0.12, -up), (0.83, -up)], hp=[(0.12, up * 0.6), (0.83, up * 0.5)], nw=[(0.13, side * 0.7), (0.38, side * 0.75), (0.55, -side * 0.7), (0.80, -side * 0.65)], hw=[(0.12, side * 0.8), (0.37, side * 0.7), (0.52, -side * 0.8), (0.78, -side * 0.6)], hr=[(0.17, 7), (0.37, 4), (0.55, -7), (0.78, -4)], pz=[(0.17, 0.008), (0.80, 0.004)], tw=[(0.20, -10), (0.50, 11), (0.80, -6)], jaw=[(0.17, 3), (0.42, 1), (0.58, 4)]).items()})


def butt(N=36, hit=16, reach=0.34):
    """a dome or a brow lowered, a run of two steps into it"""
    return lambda m: m.act(N, dict(px=[(8, -0.12), (hit, reach), (hit + 4, reach * 0.72), (N, 0)], pz=[(8, -0.03), (hit, -0.06), (N, 0)], pp=[(8, -3), (hit, 9), (N, 0)], np=[(8, 6), (hit, 24), (hit + 5, 10), (N, 0)], hp=[(8, 18), (hit, 40), (hit + 5, 22), (N, 0)], tp=[(8, 4), (hit, -12), (N, 0)], jaw=[(hit + 2, 5), (N, 0)], ap=[(8, 10), (hit, -14), (N, 0)]), [("leg_r", 8, hit, 0.34, 0, 0.10), ("leg_l", 4, 11, 0.10, 0, 0.06), ("leg_r", 24, 31, -0.34, 0, 0.07), ("leg_l", 27, 34, -0.10, 0, 0.05)], hit=hit, weapon=W("head"))


def kick(k=1.0):
    f = path("leg_r", [(5, 0, 0, 0), (10, 0.02, 0.02, 0.20 * k), (14, 0.62 * k, 0.02, 0.24 * k), (18, 0.36 * k, 0.02, 0.14 * k), (26, 0, 0, 0)], [(5, 0), (10, 30), (14, -58), (18, -10), (26, 0)], [(5, 0), (10, 44), (14, -4), (18, 14), (26, 0)])
    return lambda m: m.act(30, dict(px=[(8, -0.07), (14, 0.02), (30, 0)], pz=[(8, -0.03), (14, 0.02), (30, 0)], pp=[(8, -6), (14, -16), (30, 0)], np=[(8, -8), (14, 8), (30, 0)], hp=[(14, 8), (30, 0)], py=[(5, 0.05), (18, 0.05), (30, 0)], tp=[(14, -6), (30, 0)], jaw=[(14, 12), (30, 0)], ap=[(14, 18), (30, 0)]), hit=14, weapon=W("foot_r"), free=f)


def leap(k=1.0):
    a = lambda leg, d: path(leg, [(5 + d, 0, 0, 0), (9 + d, 0.18 * k, 0, 0.28 * k), (13 + d, 0.56 * k, 0, 0.36 * k), (18, 0.38 * k, 0, 0.10 * k), (21 - d, 0.27 * k, 0, 0), (25 + 2 * d, 0.27 * k, 0, 0), (28 + 2 * d, 0.13 * k, 0, 0.09), (32 + 2 * d, 0, 0, 0)], [(5 + d, 0), (9 + d, 40), (13 + d, -50), (18, -10), (21 - d, 0), (25 + 2 * d, 0), (28 + 2 * d, 26), (32 + 2 * d, 0)], [(5 + d, 0), (9 + d, 40), (13 + d, -14), (18, 4), (21 - d, 0)])
    return lambda m: m.act(36, dict(px=[(5, -0.06), (13, 0.30 * k), (20, 0.26 * k), (26, 0.23 * k), (36, 0)], pz=[(5, -0.13), (12, 0.28 * k), (20, -0.12), (36, 0)], pp=[(5, 6), (13, -24), (20, 4), (36, 0)], np=[(5, 4), (13, 20), (20, 4), (36, 0)], hp=[(13, 14), (36, 0)], jaw=[(9, 26), (20, 14), (36, 0)], tp=[(5, -6), (13, -20), (20, 4), (36, 0)], ap=[(5, 26), (13, -34), (20, 6), (36, 0)], aw=[(9, 30), (20, 10), (36, 0)]), hit=13, weapon=W("foot_l", "foot_r"), free=several(a("leg_l", 0), a("leg_r", 1)))


hw = lambda fr, d, **k: dict(dict(fr=fr, duty=d, lift=0.10, tw=9, nod=2.4, narrow=0.60, sway=0.03, pyw=5), **k)
hr = lambda fr, d, **k: dict(dict(fr=fr, duty=d, lift=0.20, tw=6, nod=2.6, narrow=0.48, sway=0.012, pyw=5, bob=0.03, lean=4, droop=62, fold=70, np=5, hp=-6, jaw=9, pant=2, tp=-2), **k)
STEP = lambda a, b, c, d, y=0.07: [("rear_l", a, b, 0.0, y, 0.05), ("rear_l", c, d, 0.0, -y, 0.05)]
LAX = dict(np=10, hp=6)


def hunter(big=False, arms=True):
    a = dict(Attack1=bite(34, 15, 0.26, (-14, 20), (-14, 8), 36, dx=0.28) if big else bite(30, 13, 0.28, (-16, 22), (-18, 12), 40, dx=0.30), Attack2=claw(30, 13) if arms else tail(42, 21, -34, 72, 1, 24, (-4, 6), [("leg_l", 6, 13, -0.08, 0.05, 0.07), ("leg_l", 28, 36, 0.08, -0.05, 0.06)]), Look=look(), Roar=call(90 if big else 78, 15, 33, crouch=-0.04, hold=(18, 62) if big else (16, 54), sp=1, shake=2.0), Hit=flinch(20 if big else 18, 0.9 if big else 1.0))
    return dict(gape=13, walk=hw(0.20 if big else 0.23, 0.61), run=hr(1.5 if big else 2.2, 0.36 if big else 0.33, lift=0.17 if big else 0.21), idle=dict(look=16 if big else 20, tw=13), death=dict(N=82 if big else 74, roll=82, throw=0.5, limp=dict(np=12, hp=8)), acts=a)


def small(eats=False, jump=True):
    a = dict(Attack1=bite(22, 9, 0.30, (-24, 28), (-8, 6), 38 if not eats else 16, dx=0.32), Attack2=leap() if jump else kick(), Look=look(100, 12, 40), Call=call(46, 22, 30 if not eats else 18, hold=(11, 31), sp=-2, shake=2.6, crouch=-0.04), Hit=flinch(16, 1.2))
    d = dict(gape=13, walk=hw(0.27, 0.59, nod=5, tw=6), run=hr(3.6, 0.28, lift=0.27, tw=4, fold=80, ap=8), idle=dict(N=130, look=28, tw=10, breath=5), death=dict(N=56, roll=84, throw=0.5, limp=dict(np=20, hp=8)), acts=a)
    if eats: d["graze"] = dict(way=dict(np=54, hp=4, pp=16, sp=6, pz=-0.08), z=0.03, sweep=12)
    return d


def raptor(big=False): d = small(); d["acts"] = dict(Attack1=bite(24, 10, 0.29, (-22, 26), (-10, 6), 38, dx=0.31), Attack2=leap(0.8 if big else 1.0), Attack3=claw(28 if big else 26, 12 if big else 11, ap=(38, -56)), Look=look(), Roar=call(56, 20, 34, hold=(12, 38), sp=-2, shake=2.4, crouch=-0.05, aw=[(12, 22), (38, 22), (56, 0)]), Hit=flinch(17, 1.1)); d["run"] = hr(2.6 if big else 3.4, 0.31 if big else 0.28, lift=0.24, tw=4, fold=78, ap=10); return d


def mimic(): return dict(gape=4, walk=dict(fr=0.24, duty=0.60, lift=0.10, tw=6, nod=5, narrow=0.6, sway=0.02), run=dict(fr=3.2, duty=0.30, lift=0.19, reach=0.78, tight=0.985, tw=4, nod=3, narrow=0.5, sway=0.01, bob=0.035, lean=4, np=10, hp=-10, droop=70, fold=78, tp=-3, ap=14, fp=-20), idle=dict(look=26, tw=10, breath=4), graze=dict(way=dict(np=78, nc=10, hp=-30, pp=18, pz=-0.10), z=0.02, sweep=14, amp=1.8), death=dict(N=66, roll=86, throw=0.5, limp=dict(np=30, hp=14)), acts=dict(Attack1=bite(24, 10, 0.16, (-30, 42), (10, -8), 18, nc=(18, -10), pz=(0.0, -0.06), dx=0.22), Attack2=kick(), Call=call(48, 20, 20, hold=(12, 32)), Hit=flinch(16, 1.2)))
def thief(): d = mimic(); d["graze"] = dict(way=dict(np=70, nc=6, hp=-10, pp=20, pz=-0.10), z=0.02, sweep=12, amp=1.4); d["acts"] = dict(Attack1=bite(24, 10, 0.20, (-24, 34), (4, 0), 22, dx=0.24), Attack2=kick(0.95), Attack3=claw(26, 11, ap=(34, -50)), Call=call(50, 18, 22, hold=(12, 34), aw=[(12, 24), (34, 24), (50, 0)]), Hit=flinch(16, 1.2)); d["run"] = dict(d["run"], fr=2.7, reach=0.80); return d


def scythe(big=True):
    return dict(gape=4, walk=hw(0.17, 0.63, nod=2, tw=8), run=hr(0.95, 0.42, lift=0.14, jaw=4, pant=0, fold=60, np=4, hp=-4), idle=dict(N=170, look=18, tw=9), graze=dict(solve=False, way=dict(np=22, nc=-14, hp=6, ap=-24, fp=-12), sweep=14, amp=1.3, tw=8), death=dict(N=80, roll=80, throw=0.5, limp=dict(np=24, hp=10)),
                acts=dict(Attack1=claw(36, 16, 0.16, ap=(44, -58), fp=(-26, 30), aw=(34, -18), dx=0.20, pp=(-6, 7), jaw=14), Attack2=claw(34, 15, 0.14, ap=(50, -62), both=False, dx=0.18, jaw=12), Call=call(72, 14, 20, hold=(16, 48), aw=[(16, 30), (48, 30), (72, 0)], ap=[(16, -20), (48, -20), (72, 0)]), Hit=flinch(20, 0.9)))


def dome(): d = small(True, False); d["gape"] = 3.5; d["walk"] = hw(0.24, 0.60, nod=4, tw=7); d["run"] = hr(2.8, 0.31, lift=0.22, jaw=3, pant=0, np=12, hp=2); d["graze"] = dict(way=dict(np=48, hp=6, pp=16, sp=8, pz=-0.08), z=0.03, sweep=10); d["acts"] = dict(Attack1=butt(), Attack2=kick(0.9), Call=call(50, 14, 18, hold=(12, 34)), Hit=flinch(17, 1.0)); return d
def cropper(): d = small(True, False); d["gape"] = 3.5; d["run"] = hr(3.2, 0.29, lift=0.25, jaw=3, pant=0, tw=4, fold=78); return d


def horned(horns=True):
    w = TG("horn") if horns else W("head")
    return dict(gape=3, walk=dict(fr=0.17, duty=0.66, lift=0.10, front=0.27, tw=11, nod=2.2), run=dict(fr=1.2, duty=0.42, lift=0.15, front=0.44, bob=0.03, tw=8, nod=3.0, sway=0.015, pyw=3.5, droop=58, jaw=4, np=5, hp=2), idle=dict(look=11, tw=15), graze=dict(way=dict(np=30, hp=8, sp=13, pp=6, pz=-0.04), z=0.05, sweep=8), death=dict(roll=76, throw=0.55, limp=dict(np=6, hp=-4, sr=-8, hr=-36)),
                acts=dict(Attack1=lambda m: m.act(38, dict(px=[(10, -0.12), (17, 0.26), (22, 0.20), (38, 0)], pz=[(10, -0.05), (17, -0.04), (38, 0)], pp=[(10, 3), (17, -2), (38, 0)], sp=[(10, 7), (17, 0), (22, -4), (38, 0)], np=[(10, 13), (17, 4), (22, -16), (28, -10), (38, 0)], hp=[(10, 14), (17, 9), (22, -16), (28, -8), (38, 0)], jaw=[(10, 2), (18, 9), (38, 0)], tp=[(10, 6), (18, -10), (38, 0)]), [("front_l", 9, 15, 0.24, 0, 0.09), ("front_r", 11, 17, 0.20, 0, 0.07), ("rear_l", 12, 18, 0.12, 0, 0.05), ("front_r", 24, 30, -0.20, 0, 0.06), ("front_l", 28, 34, -0.24, 0, 0.06), ("rear_l", 30, 36, -0.12, 0, 0.05)], hit=18, weapon=w),
                          Attack2=lambda m: m.act(36, dict(px=[(9, -0.05), (16, 0.12), (36, 0)], py=[(9, -0.04), (16, 0.06), (36, 0)], pz=[(9, -0.04), (16, -0.03), (36, 0)], sw=[(9, -14), (16, 16), (21, 13), (36, 0)], sp=[(9, 6), (16, 2), (36, 0)], np=[(9, 14), (16, 2), (21, -8), (36, 0)], nw=[(9, -20), (16, 22), (21, 16), (36, 0)], hw=[(9, -18), (16, 25), (21, 20), (36, 0)], hp=[(9, 16), (16, 4), (21, -8), (36, 0)], hr=[(9, 12), (16, -16), (22, -10), (36, 0)], tw=[(9, -14), (16, 20), (36, 0)], jaw=[(16, 7), (36, 0)]), [("front_l", 8, 14, 0.10, 0.08, 0.07), ("front_l", 24, 31, -0.10, -0.08, 0.05)], hit=16, weapon=w), Call=call(70, 13, 18), Hit=flinch()))


# a wide or a spiked animal does not roll on its side: its legs give way outward and it settles on its belly
DOWN = dict(roll=13, throw=0.12, splay=52, fwd=-0.05, legs=dict(rear_under=(24, -30, 20, 14, 40), rear_over=(20, -26, 16, 14, 66), front_under=(-22, 10, 14, 10, 44), front_over=(-26, 12, 14, 10, 68)), limp=dict(np=6, hp=2, hw=14, nw=10, tw=26))


def plated(spikes=True):
    w = TG("spike") if spikes else None
    return dict(gape=3.5, walk=dict(fr=0.15, duty=0.67, lift=0.09, front=0.27, tw=14, nod=2.4), run=dict(fr=0.8, duty=0.45, lift=0.13, front=0.46, tw=11, nod=3, sway=0.015, pyw=3.5, jaw=4), idle=dict(look=14, tw=20), graze=dict(way=dict(np=36, hp=-14, sp=10, pp=4), z=0.05, sweep=11), death=DOWN, acts=dict(Attack1=tail(42, 21, -42, 78, 1, 16, (-14, 2), STEP(5, 11, 30, 37), w=w), Attack2=tail(44, 22, -38, 70, -1, 14, (-26, 6), [("rear_r", 5, 11, 0.0, 0.07, 0.05), ("rear_r", 31, 38, 0.0, -0.07, 0.05)], w=w), Call=call(66, 13, 18, sp=-3), Hit=flinch()))


def armoured(clubbed=True, spikes=True):
    st = STEP(5, 11, 30, 37, 0.09)
    return dict(gape=3.5, belly=True, walk=dict(fr=0.16, duty=0.68, lift=0.11, front=0.27, tw=12, nod=2.0, stride=1.5), run=dict(fr=0.9, duty=0.45, lift=0.15, front=0.46, tw=9, nod=2.6, sway=0.015, pyw=4, jaw=4, stride=2.0), idle=dict(look=12, tw=18), graze=dict(way=dict(np=32, hp=-8, sp=12, pp=4), z=0.04, sweep=9), death=DOWN,
                acts=dict(Attack1=tail(42, 20, -40, 82, 1, 18, (-7, 1), st, 1.1, extra=dict(pz=[(10, -0.06), (20, -0.10), (42, 0)])), Attack2=tail(46, 23, -30, 68, -1, 14, (-24, 6), [("rear_r", 5, 11, 0.0, 0.09, 0.05), ("rear_r", 32, 39, 0.0, -0.09, 0.05)], 1.1) if clubbed else (lambda m: m.act(36, dict(px=[(9, -0.06), (16, 0.16), (36, 0)], py=[(9, -0.05), (16, 0.10), (36, 0)], pz=[(9, -0.05), (16, -0.04), (36, 0)], pw=[(9, -6), (16, 8), (36, 0)], sw=[(9, -12), (16, 14), (36, 0)], nw=[(9, -14), (16, 12), (36, 0)], hp=[(9, 10), (16, 4), (36, 0)], pr=[(9, -3), (16, 4), (36, 0)], tw=[(9, 14), (16, -18), (36, 0)]), [("front_l", 8, 14, 0.12, 0.12, 0.08), ("front_l", 24, 31, -0.12, -0.12, 0.05)], hit=16, weapon=TG("spike") if spikes else W("spine_02", "upperarm_l"))), Call=call(64, 12, 18, sp=-2), Hit=flinch(18, 0.8)))


def duck(heavy=False):
    rear = several(lift("front_l", 7, 18, 26, 0.10, 0.12, meta=50, follow=True), lift("front_r", 8, 19, 27, 0.14, 0.17, meta=50, follow=True))
    return dict(gape=3, walk=dict(fr=0.18, duty=0.64, lift=0.10, front=0.28, tw=11, nod=2.6), run=dict(fr=1.5 if heavy else 1.9, duty=0.36 if heavy else 0.34, lift=0.19, biped=True, bob=0.03, tw=8, nod=3, lean=-9, np=2, hp=5, droop=60, sway=0.02, jaw=4, tp=-4, tk=(46, -84, 40)), idle=dict(look=15, tw=15), graze=dict(way=dict(np=42, hp=16, sp=10, pp=5, pz=-0.02), z=0.02, sweep=12), death=dict(roll=82, throw=0.55, limp=dict(np=14, hp=8)),
                acts=dict(Attack1=tail(42, 21, -38, 76, 1, 18, (-6, 2), STEP(5, 11, 30, 37)), Attack2=lambda m: m.act(46, dict(px=[(8, -0.02), (18, -0.10), (27, 0.03), (46, 0)], pz=[(8, -0.05), (18, 0.0), (27, -0.05), (46, 0)], pp=[(8, 3), (18, -20), (27, 2), (46, 0)], sp=[(8, 3), (18, -8), (27, 3), (46, 0)], np=[(8, 8), (18, -4), (27, 12), (46, 0)], hp=[(8, 6), (18, 18), (27, 2), (46, 0)], tp=[(8, 2), (18, -14), (27, 0), (46, 0)], jaw=[(18, 16), (28, 5), (46, 0)]), hit=26, weapon=W("hand_l", "hand_r"), free=rear), Call=call(88, 18, 17, hold=(20, 64)), Hit=flinch()))


def longneck(high=True):
    rear = several(lift("front_l", 14, 34, 44, 0.03, 0.05, meta=30, follow=True), lift("front_r", 16, 35, 45, 0.05, 0.08, meta=30, follow=True))
    return dict(gape=5, walk=dict(fr=0.045, duty=0.70, lift=0.06, reach=0.46, tight=0.985, roll=0.55, front=0.27, tw=11, nod=1.2, bob=0.012, sway=0.02, prl=1.8, pyw=2.5, droop=30, fold=36), run=dict(fr=0.16, duty=0.60, lift=0.075, reach=0.60, tight=0.985, roll=0.6, front=0.30, tw=9, nod=1.8, bob=0.014, sway=0.015, prl=1.8, pyw=2.5, droop=34, fold=40, np=2), idle=dict(N=210, look=11, tw=14, breath=3, pz=-0.008), graze=dict(solve=False, N=210, way=dict(np=16, nc=-26, hp=8) if high else dict(np=26, nc=-12, hp=4), sweep=13 if high else 20, amp=1.0, tw=12), death=dict(N=112, roll=70, throw=0.5, t0=0.22, t1=0.76, limp=dict(np=18, hp=10)),
                acts=dict(Attack1=lambda m: m.act(78, dict(px=[(14, 0.0), (34, -0.07), (45, 0.03), (78, 0)], pz=[(14, -0.03), (34, -0.03), (45, -0.03), (78, 0)], pp=[(14, 1), (34, -7), (45, 2), (78, 0)], sp=[(14, 2), (34, -7), (45, 2), (78, 0)], np=[(14, 6), (36, -4), (48, 14), (78, 0)], hp=[(34, 8), (48, 10), (78, 0)], jaw=[(34, 12), (48, 5), (78, 0)], tp=[(14, 0), (34, -6), (46, 2), (78, 0)]), hit=44, weapon=W("hand_l", "hand_r"), free=rear, tl=2.5), Attack2=tail(62, 30, -36, 82, 1, 11, (-5, 2), [("rear_l", 8, 17, 0.0, 0.05, 0.04), ("rear_l", 43, 54, 0.0, -0.05, 0.04)], 2.2), Call=call(100, 12, 20, hold=(25, 72), sp=-2, crouch=-0.01), Hit=flinch(26, 0.7)))


def swim(mk):
    """afloat: the body rocking a little, the feet pushed back by turns and drawn forward; `waterline_cm`: where the water stands over the clip's ground"""
    N = 40; F = N + 1; W_ = lambda *s: mk.waves(F, s); u = np.arange(F) / N; P = mk.body(F, dict(loop=True, pz=0.012 * W_((2, 1, 0)), pr=1.6 * W_((1, 1, 0)), pp=0.8 * W_((2, 1, 0.2)), np=3 * W_((2, 1, 0.1)), hp=-3 * W_((2, 1, 0.12)), nw=4 * W_((1, 1, 0.3)), tw=8 * W_((2, 1, 0)))); feet = mk.feet0(F)
    for id_, f in feet.items(): q = 2 * np.pi * (2 * u + (0.5 if id_.endswith("_r") else 0.0)); f["ball"] = f["ball"] + np.stack([(-0.16 + 0.24 * np.cos(q)) * mk.h, 0 * q, (0.26 + 0.09 * np.sin(q)) * mk.h], 1); f["foot"] = M.turn(38 - 34 * np.sin(q), 0, 0); f["meta"] = 24 + 14 * np.cos(q)
    mk.done(P, feet); r = mk.rig; v = np.isin(r.dom, [r.ix[b] for b in ["pelvis"] + r.A.names["spine"]]); z = r.V[v, 2]; P.loop = True; P.air = True; P.extra = dict(waterline_cm=round(float(z.min() + 0.36 * (z.max() - z.min())), 1)); return P


def bird():
    flut = lambda m: m.act(44, dict(pz=[(8, 0.03), (32, 0.03), (44, 0)], pp=[(8, -9), (32, -8), (44, 0)], np=[(8, -6), (32, -5), (44, 0)], hp=[(8, 8), (32, 7), (44, 0)], aw=[(6, 46), (10, 22), (14, 50), (18, 24), (22, 50), (26, 24), (31, 44), (44, 0)], ar=[(6, 34), (10, 10), (14, 36), (18, 10), (22, 36), (26, 10), (31, 26), (44, 0)], fw=[(8, 16), (30, 14), (44, 0)], jaw=[(10, 12), (28, 8), (44, 0)], tw=[(10, 14), (18, -14), (26, 14), (44, 0)]))
    return dict(gape=2, swim=1, walk=dict(fr=0.16, duty=0.62, lift=0.14, tw=8, nod=5, narrow=0.7, sway=0.05, prl=4, pyw=5), run=dict(fr=1.3, duty=0.42, lift=0.20, tw=6, nod=4, narrow=0.6, sway=0.03, lean=3, bob=0.03), idle=dict(look=26, tw=10), graze=dict(way=dict(np=74, nc=8, hp=-6, pp=12, pz=-0.06), z=0.02, sweep=12, amp=1.6), death=dict(N=54, roll=82, throw=0.4, limp=dict(np=34, hp=14)), acts=dict(Attack1=bite(22, 9, 0.12, (-18, 40), (4, -4), 16, dx=0.18), Flutter=flut, Call=call(44, 14, 18, hold=(11, 30)), Hit=flinch(16, 1.2)))


def crawler(): d = armoured(); return dict(gape=3, belly=True, walk=dict(fr=0.30, duty=0.62, lift=0.14, front=0.5, tw=26, nod=1, narrow=1.0, pyw=13, prl=1.5, stride=1.7, roll=0.5), run=dict(fr=2.2, duty=0.44, lift=0.20, front=0.5, tw=34, nod=1.5, narrow=1.0, pyw=17, prl=2, stride=2.6, roll=0.5), idle=dict(look=16, tw=14), death=dict(roll=168, throw=0.3, limp=dict(np=6)), acts=dict(Attack1=bite(18, 7, 0.10, (-8, 6), (-14, 10), 24, step=None), Look=look(100, 14, 30), Hit=flinch(14, 0.8)))


SETS = {"bird": bird, "wader": lambda: {k: v for k, v in bird().items() if k != "swim"}, "crawler": crawler, "hunter": hunter, "giant": lambda: hunter(True), "giant_noarms": lambda: hunter(True, False), "hunter_noarms": lambda: hunter(False, False), "small": small, "cropper": cropper, "raptor": raptor, "raptor_big": lambda: raptor(True), "mimic": mimic, "thief": thief, "scythe": scythe, "dome": dome, "horned": horned, "hornless": lambda: horned(False), "plated": plated, "plated_bare": lambda: plated(False), "clubbed": armoured, "spiked": lambda: armoured(False), "shoving": lambda: armoured(False, False), "duck": duck, "duck_heavy": lambda: duck(True), "high": longneck, "level": lambda: longneck(False)}


def lay(a, b):
    """b's numbers over a's, dict in dict"""
    for k, v in b.items(): a[k] = lay(dict(a[k]), v) if isinstance(v, dict) and isinstance(a.get(k), dict) else v
    return a


def anim(A): a = lay(SETS[A.p["acts"]](), A.p.get("move", {})); a["gape"] = A.gape; return a


def softer(a, name, i):
    """the gait's or the death's numbers for the i-th try"""
    if name in ("Walk", "Run"): g = dict(a[name.lower()]); s = 0.90 ** i; g["reach"] = g.get("reach", 1.02) * s; g["fr"] = g["fr"] * s; g["droop"] = g.get("droop", 52) * (1 - 0.06 * i); g["narrow"] = min(1.0, g.get("narrow", 0.75) + 0.10 * i); g["fold"] = g.get("fold", 62) * (1 - 0.07 * i); g["tight"] = min(g.get("tight", 0.975), 0.98) - 0.004 * i; return dict(a, **{name.lower(): g})
    if name == "Death": d = dict(a.get("death", {})); r = d.get("roll", 84); d["roll"] = [r, min(r + 6, 90), r - 8, r + 3, 88][i % 5]; d["limit"] = d.get("limit", 40) + 8 * i; return dict(a, death=d)
    if name in ("Idle", "Graze"): g = dict(a.get(name.lower(), {})); g["look"] = g.get("look", 12) * (1 - 0.15 * i); g["pz"] = g.get("pz", -0.012) - 0.012 * i if name == "Idle" else g.get("pz", 0); g["way"] = {k: v * (1 - 0.12 * i) for k, v in g.get("way", {}).items()}; g["solve"] = g.get("solve", True) and i < 2; return dict(a, **{name.lower(): g})
    return a


def make(mk, name):
    a = mk.a
    if name == "Idle": return mk.idle()
    if name == "Graze": return mk.graze()
    if name in ("Walk", "Run"): return mk.gait(name == "Run")
    if name == "Death": return mk.death()
    if name == "Swim": return swim(mk)
    return a["acts"][name](mk)


def names(a): return ["Idle"] + (["Graze"] if "graze" in a else []) + ["Walk"] + (["Run"] if "run" in a else []) + (["Swim"] if a.get("swim") else []) + list(a["acts"]) + ["Death"]

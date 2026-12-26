"""dino32_coats.py: the dinosaurs' coats: what each texel's colour, roughness and height are (dino32_skin.py's Ctx tells it where on the
animal it is). `coat` lays what every hide has (a dark back and a pale belly, scales of several sizes, folds where the body bends, dirt in the
hollows, dust on the feet, the mouth, the eyes, horn and teeth); each kind gives its colours, its pattern and its scales. The patterns
are those of living animals: a tapir's shield, a monitor's rosettes, a bongo's stripes, a heron's crest, a tiger's flank."""
import math
import numpy as np
import dino32_sdf as D
from dino32_skin import hexc, ss, mixc, scales, folds

F = np.float32
LIMB = ("thigh", "shin", "meta", "foot", "upperarm", "forearm", "wrist", "hand", "finger", "wing")


def mouth(c):
    """how much a texel is the mouth's inside: the palate, the jaw's upper face"""
    A = c.A; jw = next((p for p in A.field.prims if p.name == "jaw"), None)
    if jw is None: return np.zeros(c.n, F)
    t, a, b, e, R = D.threaded(lambda s: jw.loft_uv(np.abs(c.P[s]) * np.array([1, 1, 1], F)), c.n); q = np.abs(a) / R[:, 0]; fr = t / (jw.m - 1)
    uh, uj = A.hf.v(0, 0, 1).astype(F), A.jf.v(0, 0, 1).astype(F); hd, jd = c.share("head"), c.share("jaw"); inn = ss(1.05, 0.85, q) * ss(0.0, 0.12, fr)
    return np.clip(ss(0.25, 0.7, -(c.N @ uh)) * hd * inn * (b > 0) + ss(0.35, 0.75, c.N @ uj) * jd * inn, 0, 1) * (c.tag == "skin")


def tint(col, k, amt):
    """a value a scale, each a little lighter or darker"""
    return col * (1 + amt * (k - 0.5))[:, None]


def horn_look(c, m, base, tip, along, seed=9, ring=0.0, rough=(0.62, 0.34)):
    """keratin: dull and scored at the root, polished at the tip, growth rings across it"""
    n = c.noise(0.012 * c.size, 4, seed, P=c.P); v = np.clip(along + 0.12 * n, 0, 1); col = mixc(c.fill(base), tip, ss(0.25, 0.95, v)); st = c.noise(0.02 * c.size, 3, seed + 3, st=(0.3, 4, 4)); col *= (1 + 0.16 * st + 0.10 * n)[:, None]
    h = 0.0006 * c.size * (0.5 * st + ring * np.sin(along * 60 + 3 * n) * (1 - v)); return col, rough[0] + (rough[1] - rough[0]) * ss(0.2, 0.9, v) + 0.08 * n, h.astype(F)


def eye_look(c, m, iris, edge, slit):
    """the eyeball: along it from the back to the front, the pupil at the front"""
    ang = (1 - c.par[:, 0]) * 180; rd = c.par[:, 1] * 2 * math.pi; x, y = ang * np.cos(rd), ang * np.sin(rd); r = np.hypot(x, y); col = mixc(c.fill(edge), iris, ss(60, 46, r)); fib = 0.5 + 0.5 * np.sin(rd * 23 + 2 * np.sin(rd * 7)); col *= (0.82 + 0.30 * fib * ss(50, 22, r))[:, None]
    col = mixc(col, edge, 0.75 * ss(44, 52, r)); pu = np.hypot(x / (0.30 if slit else 0.9), y / 1.25) if slit else r; return mixc(col, "#050403", ss(22, 18, pu) if slit else ss(17, 14, pu)), np.full(c.n, 0.07, F), np.zeros(c.n, F)


def coat(back, flank, belly, limb=None, pattern=None, sizes=(1, 1, 1), beak=("#4A4238", "#2A2622"), horn=("#6E6250", "#2B2621"), claw=("#4A4035", "#1E1A17"), iris="#B9772A", eye_edge="#1A120C", slit=False, tooth=("#8A7448", "#D8CDAE"),
         zones=None, dust="#8C7A5E", mottle=0.16, warp=0.35, line=(0.15, -0.55), rough=0.74, feature=0.0, fold=1.0, feather=None, scute=None, plate=None, flesh="#5C322E", grain=1.0, belly_scale=1.0, tongue="#80443E", sheet=None):
    def fn(c):
        size = c.size = float(np.ptp(c.P[:, 0])); n = c.n; A = c.A; big = c.noise(0.11 * size, 4, 1); mid = c.noise(0.035 * size, 4, 2); fine = c.noise(max(0.006 * size, 4 * c.px), 4, 3); lb = c.share(*LIMB); hd = np.clip(c.share("head", "jaw"), 0, 1)
        out = (c.N[:, 1] * np.sign(c.P[:, 1])); v = c.vb + warp * 0.6 * big + 0.12 * mid; w = np.where(lb > 0.5, np.clip(0.35 + 0.0 * v, -1, 1), v)
        # ---- the hide's ground: back, flank, belly; the limbs the flank's, paler inside
        col = mixc(c.fill(flank), back, ss(line[0], 0.95, v) * (1 - lb)); bl = ss(line[1] + 0.25, line[1] - 0.35, v) * (1 - ss(0.15, 0.6, lb)); hz = A.hf.v(0, 0, 1).astype(F); bl = np.maximum(bl * (1 - hd), hd * ss(-0.15, -0.75, c.N @ hz + 0.25 * mid)); col = mixc(col, belly, bl)
        inner = ss(0.05, -0.6, out) * ss(0.3, 0.8, lb); col = mixc(col, belly, 0.45 * inner)
        if limb is not None: col = mixc(col, limb, ss(0.3, 0.9, lb) * (1 - 0.6 * inner))
        if pattern is not None: col = pattern(c, col, dict(v=v, bl=bl, lb=lb, hd=hd, big=big, mid=mid, fine=fine, size=size, out=out))
        col = col * (1 + mottle * (0.7 * big + 0.6 * mid) + 0.10 * fine)[:, None]
        # ---- its relief
        s0 = 0.0042 * size * sizes[0]; fold_w = 0.02 * size; trunk = np.clip(1 - lb - hd, 0, 1); ft = ss(0.10 * A.leg_len, 0.0, c.P[:, 2]) * ss(0.3, 0.7, lb)
        lay = [(s0 * 1.5 * grain, 0.0011 * size, trunk * (1 - bl) * ss(-0.35, 0.35, mid + 0.25) + 0.25 * lb, 1), (s0 * grain, 0.0008 * size, trunk * (1 - bl) * ss(0.35, -0.35, mid + 0.25) + 0.6 * lb, 2), (s0 * 1.25 * belly_scale, 0.0006 * size, trunk * bl, 3), (s0 * 0.75 * sizes[1], 0.0007 * size, hd, 4), (s0 * 1.5 * sizes[2], 0.0012 * size, ft, 5)]
        H, K, Gv = scales(c, lay); fm = np.zeros(n, F)
        if feature > 0:                                                    # (great lone scales strewn among the small, each in a ring of its own)
            sz = 0.021 * size; dm, kk = c.cells(sz, 21); m = ss(1 - feature, 1 - feature + 0.05, kk) * trunk * (1 - bl) * ss(-0.5, 0.2, v); dome = np.clip(dm * 1.25, 0, 1); H = H * (1 - 0.75 * m * ss(0.15, 0.5, dome)) + m * 0.0021 * size * ss(0.12, 0.75, dome); Gv = np.maximum(Gv * (1 - m), m * ss(0.30, 0.05, dm) * 0.8); fm = m * ss(0.2, 0.6, dome)
        jt = np.clip(4 * c.share("shin", "forearm") * c.share("thigh", "upperarm") + 4 * c.share("meta", "wrist") * c.share("shin", "forearm") + 3 * c.share("foot", "hand") * c.share("meta", "wrist"), 0, 1); nk = np.clip(c.share("neck") + 0.6 * c.share(A.names["spine"][-1]), 0, 1) * (1 - lb); tl = c.share("tail")
        hs = np.clip(4 * lb * (1 - lb), 0, 1); fd = folds(c, c.s, fold_w * 1.2, 0.0030 * size * fold, nk * (0.45 + 0.55 * ss(0.4, -0.4, v)) + 0.16 * tl + 0.10 * trunk, 5) + folds(c, c.P[:, 2] + 0.35 * c.P[:, 0], fold_w * 0.85, 0.0026 * size * fold, np.clip(jt + 0.22 * lb * (1 - ft), 0, 1), 8) + folds(c, c.P[:, 0] - 0.5 * c.P[:, 2], fold_w * 1.3, 0.0028 * size * fold, 0.8 * hs, 11) + folds(c, c.P[:, 0], fold_w * 0.5, 0.0011 * size * fold, 0.5 * hd * (1 - mouth(c)), 14)
        fl = np.clip(-fd / max(0.0028 * size * max(fold, 1e-3), 1e-6), 0, 1); h = H + fd + 0.0009 * size * fine * 0.5 + 0.0016 * size * mid * 0.6
        hol = np.clip(c.cav / (0.0016 * size), -1, 1); col = tint(col, K, 0.20); col = col * (1 - 0.34 * Gv - 0.30 * fl - 0.10 * np.clip(hol, 0, 1) + 0.10 * np.clip(-hol, 0, 1) + 0.10 * fm)[:, None]; rg = rough + 0.08 * fine + 0.10 * Gv - 0.10 * np.clip(-hol, 0, 1) - 0.06 * fm
        col = col * (0.62 + 0.38 * ss(0.2, 0.8, c.ao))[:, None]
        # ---- shapes of their own colour (a frill, a crest, a beak, a club)
        for z in ("beak",):
            m = c.z(z)
            if m.max() > 0.01: a, r, hh = horn_look(c, m, beak[0], beak[1], ss(-0.1, 0.6, big + 0.4)); k = ss(0.35, 0.65, m); col = mixc(col, a, k); rg = rg * (1 - k) + r * k; h = h * (1 - k) + hh * k
        if zones: col, rg, h = zones(c, col, rg, h, dict(v=v, bl=bl, lb=lb, hd=hd, big=big, mid=mid, fine=fine, size=size, K=K, Gv=Gv))
        m = c.z("nostril"); m = m if m.max() > 0 else np.zeros(n, F); nd = np.zeros(n, F)
        for p in A.field.prims:
            if p.zone == "nostril": q = np.abs(c.P * np.array([1, 1, 1], F)); q[:, 1] = np.abs(c.P[:, 1]); d = p.dist(q); nd = np.maximum(nd, ss(0.10 * float(p.r.max()), -0.35 * float(p.r.min()), d))
        col = mixc(col, "#1A0F0C", 0.92 * nd); rg = rg * (1 - nd) + 0.45 * nd
        lid = c.z("lid"); 
        if lid.max() > 0.01: col = mixc(col, col * 0.62, ss(0.4, 0.8, lid)); rr = np.zeros(n, F); 
        for ce, lk, r, _ in A.eyes: q = np.abs(c.P - 0); q = c.P.copy(); q[:, 1] = np.abs(q[:, 1]); d = np.linalg.norm(q - ce.astype(F), axis=1) / r; k = ss(1.22, 1.06, d) * (c.tag == "skin"); col = mixc(col, "#120B09", 0.85 * k); rg = rg * (1 - k) + 0.32 * k; h = h + 0.0006 * size * np.sin(d * 16) * ss(2.2, 1.3, d) * ss(1.0, 1.2, d) * (c.tag == "skin")
        mo = mouth(c); fc = c.fill(flesh) * (1 + 0.25 * mid + 0.2 * fine)[:, None] * (0.35 + 0.65 * ss(0.15, 0.75, c.ao))[:, None]; col = mixc(col, fc, mo); rg = rg * (1 - mo) + 0.34 * mo; h = h * (1 - mo) + mo * 0.0008 * size * mid
        gr = ss(0.16, 0.0, c.P[:, 2] / A.leg_len + 0.06 * mid) * ss(0.3, 0.7, lb); col = mixc(col, dust, 0.45 * gr); rg = np.clip(rg + 0.1 * gr, 0.3, 0.97)
        # ---- the pieces
        for tg in sorted(set(c.tag[c.tag != "skin"])):
            m = c.tag == tg; al = c.par[:, 0]
            if tg == "eye": a, r, hh = eye_look(c, m, iris, eye_edge, slit)
            elif tg == "tooth": a, r, hh = mixc(c.fill(tooth[0]), tooth[1], ss(0.22, 0.6, al + 0.10 * mid)), np.full(n, 0.30, F), np.zeros(n, F); a = mixc(a, "#4A2A20", ss(0.30, 0.16, al) * 0.6)
            elif tg == "tongue": a, r, hh = c.fill(tongue) * (1 + 0.2 * mid + 0.15 * fine)[:, None], np.full(n, 0.32, F), 0.0006 * size * fine
            elif tg == "gum": a, r, hh = c.fill(flesh) * (1 + 0.2 * mid)[:, None], np.full(n, 0.34, F), np.zeros(n, F)
            elif tg in ("claw", "nail"):
                a, r, hh = horn_look(c, m, claw[0], claw[1], al if tg == "claw" else 0.15 + 0.3 * al, 12)
                if tg == "nail": a = a * 0.66; r = r + 0.16
                a = mixc(a, dust, 0.30 * ss(0.12, 0.0, c.P[:, 2] / A.leg_len))
            elif tg in ("horn", "spike"): a, r, hh = horn_look(c, m, horn[0], horn[1], al, 9, 0.6)
            elif tg == "ossicle": a, r, hh = horn_look(c, m, horn[0], horn[0], al, 10); a = mixc(a, col, 0.35)
            elif tg == "scute" and scute: a, r, hh = horn_look(c, m, scute[0], scute[1], al, 15); pt = c.noise(0.008 * size, 3, 31); hh = hh + 0.0014 * size * pt; a *= (1 + 0.34 * pt + 0.10 * big)[:, None]; r = np.clip(r + 0.18, 0, 0.92)
            elif tg == "plate" and plate: a, r, hh = plate(c, dict(big=big, mid=mid, fine=fine, size=size))
            elif tg.startswith("feather") and feather: a, r, hh = feather(c, tg, dict(big=big, mid=mid, fine=fine, size=size, v=v, col=col))
            elif tg.startswith("membrane") and sheet: a, r, hh = sheet(c, tg, dict(big=big, mid=mid, fine=fine, size=size))
            else: a, r, hh = horn_look(c, m, horn[0], horn[1], al)
            col = np.where(m[:, None], a, col); rg = np.where(m, r, rg); h = np.where(m, hh, h)
        return dict(col=np.clip(col, 0.012, 0.93), rough=np.clip(rg, 0.05, 0.97), h=h.astype(F))
    return fn


# ================================================================================================ patterns
def bands(c, x, step, wob, seed, th=0.0, edge=0.25, noise=None):
    """stripes across x (cm), their edges wandering, broken: 0..1"""
    w = c.noise(step * 1.6, 3, seed); return ss(th - edge, th + edge, np.sin(x / step * 2 * math.pi + wob * w) + 0.35 * c.noise(step * 0.5, 3, seed + 1))


def spots(c, size, seed, lo=0.25, hi=0.4, keep=0.6, jitter=None):
    """blotches with gaps: 0..1, each cell kept or not"""
    f1, f2, k = D.threaded(lambda s: D.worley(c.P[s] / size + 0.25 * np.stack([D.vnoise(c.P[s] / (size * 0.45), seed + 60 + i) for i in range(3)], 1), seed), c.n); return ss(hi, lo, f1 + 0.10 * c.noise(size * 0.3, 2, seed + 5)) * (k < keep), f1, k


def trike(back, flank, belly, face, spot, rim, **kw):
    """a rhinoceros's plain hide with a darker saddle and faint broken bars; the frill has two great eyes, as a moth's wing"""
    def pat(c, col, q):
        b = bands(c, c.s + 0.25 * c.P[:, 2], 0.085 * q["size"], 1.4, 31, 0.35, 0.5); col = mixc(col, back, 0.45 * b * (1 - q["bl"]) * (1 - q["hd"]) * (1 - 0.8 * q["lb"])); return mixc(col, face, 0.55 * q["hd"])
    def zn(c, col, rg, h, q):
        m = ss(0.3, 0.7, c.z("frill")); L = c.A.frill; d = c.P - L["o"].astype(F); u = d @ L["d"].astype(F); y = np.abs(c.P[:, 1]); front = ss(-0.1, 0.4, c.N @ L["n"].astype(F))
        e = np.hypot((u - 74) / 30, (y - 44) / 25) + 0.10 * q["mid"]; f = mixc(c.fill(flank), face, 0.6 + 0.3 * q["mid"]); f = mixc(f, rim, 0.55 * ss(0.62, 0.95, np.hypot((u - 64) / 78, y / 92) + 0.08 * q["mid"])); f = mixc(f, spot, 0.85 * ss(1.0, 0.86, e) * front); f = mixc(f, "#17110E", 0.8 * ss(0.55, 0.42, e) * front); f = mixc(f, belly, 0.5 * ss(1.16, 1.06, e) * ss(0.98, 1.06, e) * front)
        rays = c.ridged(7, 3, 44, st=(0.25, 1, 0.25)); col = mixc(col, f * (1 - 0.25 * q["Gv"] + 0.12 * (q["K"] - 0.5) + 0.12 * rays - 0.1)[:, None], m); return col, rg - 0.06 * m, h * (1 - 0.35 * m) + m * 0.7 * (rays - 0.5)
    return coat(back, flank, belly, pattern=pat, zones=zn, feature=0.34, **kw)


trike_a = trike("#4E4636", "#7D6C50", "#B39F7A", "#6B5A44", "#A8512C", "#5A3B28", horn=("#857458", "#2F2922"), beak=("#5A4F40", "#2C2621"), iris="#C07A26")
trike_b = trike("#2F3A3A", "#5B6B62", "#A5A78E", "#4A5751", "#C9A13B", "#2E3634", horn=("#A39677", "#3C352B"), beak=("#6E6552", "#38322A"), iris="#D0A030", dust="#7C705A")


def zone_paint(c, col, h, m, a, rays=None, q=None):
    """a zone's own colour a, its scales' shade kept, its rays' height"""
    a = a * (1 - 0.25 * q["Gv"] + 0.12 * (q["K"] - 0.5))[:, None]; h2 = h if rays is None else h * (1 - 0.4 * m) + m * rays; return mixc(col, a, m), h2


def stego(back, flank, belly, bar, pl, **kw):
    """upright bars down the flanks, broken by the shoulder and hip; the plates flushed with blood, dark at the rim; pl: root, blush, rim"""
    def pat(c, col, q):
        b = bands(c, c.s + 0.18 * c.P[:, 2], 0.072 * q["size"], 1.1, 33, 0.30, 0.35); b *= ss(-0.75, 0.0, q["v"]) * (1 - q["hd"]) * (1 - 0.75 * q["lb"]); col = mixc(col, bar, 0.72 * b); r = bands(c, c.P[:, 2], 0.045 * q["size"], 1.0, 36, 0.45, 0.4) * q["lb"]; col = mixc(col, bar, 0.35 * r); return mixc(col, back, 0.4 * q["hd"])
    def plate(c, q):
        al = c.par[:, 0]; ed = np.abs(np.cos(2 * math.pi * c.par[:, 1])); v = c.ridged(0.030 * q["size"], 3, 52, st=(1.5, 1, 0.45)); a = mixc(c.fill(flank), pl[0], ss(0.02, 0.20, al)); a = mixc(a, pl[1], ss(0.15, 0.5, al + 0.12 * q["mid"]) * (0.65 + 0.35 * v)); rim = np.maximum(ss(0.74, 0.97, al + 0.10 * q["mid"]), ss(0.80, 1.0, ed + 0.08 * q["mid"]) * ss(0.1, 0.4, al)); a = mixc(a, pl[2], 0.85 * rim)
        a *= (1 + 0.30 * (v - 0.75) + 0.10 * q["fine"])[:, None]; return a, 0.55 + 0.08 * q["fine"] - 0.08 * rim, (0.0016 * q["size"] * v + 0.0004 * q["size"] * q["fine"]).astype(F)
    return coat(back, flank, belly, pattern=pat, plate=plate, feature=0.25, **kw)


def anky(back, flank, belly, scute, knob, **kw):
    """a dry earth's hide under a coat of bone: a darker saddle between the rows of plates"""
    def pat(c, col, q):
        m = q["big"] * 0.7 + q["mid"] * 0.6; col = mixc(col, back, 0.5 * ss(0.0, 0.5, m) * (1 - q["bl"])); return mixc(col, flank, 0.35 * q["hd"])
    def zn(c, col, rg, h, q):
        m = ss(0.3, 0.7, c.z("club")); kn = c.noise(0.012 * q["size"], 4, 61); pit = ss(0.35, 0.75, c.noise(0.006 * q["size"], 3, 63)); a = mixc(c.fill(knob[0]), knob[1], ss(-0.4, 0.5, kn)) * (1 - 0.35 * pit)[:, None]; return mixc(col, a, m), rg * (1 - m) + (0.62 + 0.1 * pit) * m, h * (1 - m) + m * 0.0022 * q["size"] * (kn - 0.6 * pit)
    return coat(back, flank, belly, pattern=pat, zones=zn, scute=scute, feature=0.55, **kw)


def para(back, flank, belly, stripe, crest, **kw):
    """a grazer's stripes: pale and narrow down the flank, close on the haunch; the crest banded; crest: ground, band, tip"""
    def pat(c, col, q):
        b = bands(c, c.s + 0.30 * c.P[:, 2] - 0.05 * q["size"] * q["mid"], 0.034 * q["size"], 0.9, 41, 0.62, 0.22); b *= ss(-0.45, 0.1, q["v"]) * (1 - ss(0.75, 1.0, q["v"])) * (1 - q["hd"]) * (1 - 0.7 * c.share("neck")); col = mixc(col, stripe, 0.62 * b); t = c.share("tail"); r = bands(c, c.s, 0.06 * q["size"], 0.7, 44, 0.1, 0.3); return mixc(col, back, 0.6 * r * t)
    def zn(c, col, rg, h, q):
        m = ss(0.3, 0.7, c.z("crest")); L = c.P @ c.A.hf.v(-0.88, 0, 0.47).astype(F); lo, hi = np.percentile(L[m > 0.5], (1, 99)); t = np.clip((L - lo) / (hi - lo), 0, 1); a = mixc(c.fill(crest[0]), crest[1], bands(c, L, 0.052 * q["size"], 0.5, 47, 0.0, 0.25) * ss(0.1, 0.3, t)); a = mixc(a, crest[2], ss(0.80, 0.93, t + 0.05 * q["mid"])); col, h = zone_paint(c, col, h, m, a, 0.0006 * q["size"] * q["mid"], q); fc = q["hd"] * (1 - m) * ss(0.1, 0.5, c.N @ c.A.hf.v(0, 0, 1).astype(F)); return mixc(col, crest[0], 0.35 * fc), rg - 0.10 * m, h
    return coat(back, flank, belly, pattern=pat, zones=zn, feature=0.0, sizes=(0.85, 1, 1), **kw)


def galli(back, flank, belly, neck, face, dark, **kw):
    """an ostrich's: downy, the back barred and shaggy, the neck and shanks bare"""
    def dn(c, q):
        a = math.radians(-18); X = c.P[:, 0] * math.cos(a) + c.P[:, 2] * math.sin(a); Z = -c.P[:, 0] * math.sin(a) + c.P[:, 2] * math.cos(a); w = 0.0035 * q["size"]; Q = np.stack([X / (w * 6), c.P[:, 1] / w, Z / w], 1).astype(F); f1, f2, k = D.threaded(lambda s: D.worley(Q[s] / 2.2 + 0.2 * D.vnoise(Q[s] / 3, 71)[:, None], 72), c.n); st = D.threaded(lambda s: D.fbm(Q[s] * np.array([1, 2.4, 2.4], F), 2, 74), c.n); return f1, k, st
    def body(c, q): return np.clip(1 - c.share("head", "jaw", "shin", "meta", "foot", "forearm", "hand", "neck_02", "neck_03") * 1.3, 0, 1)
    def pat(c, col, q):
        nk = np.clip(c.share("neck_02", "neck_03") + 0.5 * c.share("neck_01"), 0, 1); col = mixc(col, neck, 0.85 * nk); col = mixc(col, face, 0.8 * q["hd"]); sh = c.share("shin", "meta", "foot"); return mixc(col, neck, 0.6 * ss(0.3, 0.9, sh))
    def zn(c, col, rg, h, q):
        m = body(c, q); f1, k, st = dn(c, q); a = col * (1 + 0.38 * (k - 0.5) + 0.22 * st)[:, None]; b = ss(0.35, 0.65, k + 0.25 * q["mid"]) * ss(0.0, 0.8, q["v"]) * (1 - q["bl"]); a = mixc(a, dark, 0.55 * b); a = mixc(a, dark, 0.35 * ss(0.55, 0.85, f1)); t = c.share("tail") * bands(c, c.s, 0.05 * q["size"], 0.6, 78, 0.0, 0.3); a = mixc(a, dark, 0.5 * t); return mixc(col, a, m), rg * (1 - m) + 0.86 * m, h * (1 - m) + m * 0.0014 * q["size"] * (0.7 * (1 - np.clip(f1, 0, 1)) + 0.4 * st)
    return coat(back, flank, belly, pattern=pat, zones=zn, mottle=0.10, sizes=(0.7, 0.9, 0.9), fold=0.5, **kw)


def brachio(back, flank, belly, patch, seam, throat, **kw):
    """a giraffe's: great darker patches with pale seams on the neck, shoulder and flank, going to nothing on the legs"""
    def pat(c, col, q):
        sz = 0.055 * q["size"]; Q = c.P / sz; f1, f2, k = D.threaded(lambda s: D.worley(Q[s] + 0.35 * np.stack([D.vnoise(Q[s] * 1.7, 80 + i) for i in range(3)], 1), 81), c.n); e = f2 - f1; m = ss(0.06, 0.22, e + 0.05 * q["mid"]) * ss(-0.75, -0.1, q["v"]) * (1 - 0.85 * q["lb"]) * (1 - q["hd"]); s_ = ss(0.16, 0.04, e) * ss(-0.75, -0.1, q["v"]) * (1 - 0.85 * q["lb"]) * (1 - q["hd"]); col = mixc(col, patch, m * (0.34 + 0.38 * k)); col = mixc(col, seam, 0.38 * s_)
        nk = c.share("neck") * ss(-0.2, -0.8, q["v"]); return mixc(col, throat, 0.45 * nk)
    return coat(back, flank, belly, pattern=pat, feature=0.0, sizes=(0.42, 1.2, 0.5), fold=0.62, **kw)


def hunter(back, flank, belly, bar, face, brow, step=0.05, amount=0.75, spot=None, crest=None, wob=1.3, tilt=0.25, th=0.25, **kw):
    """a stalker's bars (a tiger's, wandering and forked) or a monitor's rosettes; the face darker, the brow bright. spot: (size share, keep)"""
    def pat(c, col, q):
        if spot: b, f1, k = spots(c, spot[0] * q["size"], 91, 0.30, 0.46, spot[1]); core = ss(0.16, 0.28, f1); b = b * (0.55 + 0.45 * core)
        else: b = bands(c, c.s + tilt * c.P[:, 2] + 0.5 * step * q["size"] * q["mid"], step * q["size"], wob, 91, th, 0.22)
        b = b * ss(-0.65, 0.05, q["v"]) * (1 - 0.9 * q["hd"]); col = mixc(col, bar, amount * b * (1 - 0.35 * q["lb"])); lg = bands(c, c.P[:, 2] + 0.3 * c.P[:, 0], step * 0.62 * q["size"], 1.1, 95, 0.35, 0.3) * q["lb"] * ss(-0.5, 0.4, q["out"]); col = mixc(col, bar, 0.45 * amount * lg); up = ss(-0.2, 0.5, c.N @ c.A.hf.v(0, 0, 1).astype(F)); return mixc(col, face, q["hd"] * (0.25 + 0.55 * up) * (0.8 + 0.4 * q["mid"]))
    def zn(c, col, rg, h, q):
        hz = c.A.hf; e = [np.asarray(e_[0], F) for e_ in c.A.eyes][:1]
        if e: y = c.P.copy(); y[:, 1] = np.abs(y[:, 1]); r = c.A.eyes[0][2]; d = y - e[0]; f = np.hypot(d @ hz.v(1, 0, 0).astype(F) / 4.4, (d @ hz.v(0, 0, 1).astype(F) - 1.7 * r) / 1.25) / r; m = ss(1.15, 0.5, f + 0.45 * q["mid"] + 0.25 * q["fine"]) * ss(0.4, 0.8, q["hd"]) * (c.tag == "skin") * ss(0.35, 0.80, y[:, 1] / max(e[0][1], 1e-3)); col = mixc(col, brow, 0.62 * m)
        if crest is not None and "crest" in c.zone: m = ss(0.3, 0.7, c.z("crest")); col, h = crest(c, col, h, m, q); rg = rg - 0.08 * m
        if "sail" in c.zone and c.A.sail: col, h, rg = c.A.sail(c, col, h, rg, q)
        return col, rg, h
    return coat(back, flank, belly, pattern=pat, zones=zn, **kw)


def crest_two(ground, edge, streak):
    """a display crest: bright, dark at its rim, streaked from its root"""
    def fn(c, col, h, m, q):
        u = c.P @ c.A.hf.v(0, 0, 1).astype(F); lo, hi = np.percentile(u[m > 0.5], (2, 99)); t = np.clip((u - lo) / (hi - lo), 0, 1); r = c.ridged(0.012 * q["size"], 3, 101, st=(1.6, 1, 0.5)); a = mixc(c.fill(ground), streak, ss(0.72, 0.9, r)); a = mixc(a, edge, ss(0.62, 0.95, t + 0.12 * q["mid"])); return zone_paint(c, col, h, m, a, 0.0008 * q["size"] * r, q)
    return fn


def spino(back, flank, belly, bar, face, brow, sail, crest, **kw):
    """a crocodile's bars; the sail with a row of great flushed ovals between its rays; sail: ground, oval, rim"""
    def paint(c, col, h, rg, q):
        m = ss(0.35, 0.75, c.z("sail")) * ss(332, 352, c.P[:, 2]); x = c.P[:, 0]; top = np.interp(x, np.linspace(-190, 300, 80), [c.A.sail_top(v) for v in np.linspace(-190, 300, 80)]); t = np.clip((c.P[:, 2] - 332) / np.maximum(top - 332, 20), 0, 1.05); w = x + 0.1 * (c.P[:, 2] - 332) + 5 * q["mid"]; cell = ((w + 150) / 62) % 1 - 0.5; e = np.hypot(cell / 0.40, (t - 0.60) / 0.27) + 0.12 * q["mid"]; r = c.ridged(9, 3, 111, st=(1.3, 1, 0.4)); a = mixc(c.fill(back), sail[0], ss(0.02, 0.35, t)); a = mixc(a, sail[1], 0.9 * ss(1.02, 0.80, e)); a = mixc(a, sail[2], 0.7 * ss(1.30, 1.12, e) * ss(0.95, 1.06, e)); a = mixc(a, sail[2], ss(0.88, 0.99, t + 0.05 * q["mid"])); a *= (1 + 0.25 * (r - 0.7))[:, None]; col, h = zone_paint(c, col, h, m, a, 0.5 * r, q); return col, h, rg - 0.08 * m
    base = hunter(back, flank, belly, bar, face, brow, crest=crest, **kw)
    def fn(c): c.A.sail = paint; return base(c)
    return fn


def raptor(back, flank, belly, bar, quill, face, crestc, tipc, gloss=0.8, **kw):
    """a hawk's plumage: the skin itself painted as small overlapping feathers; the great vanes barred, their shafts pale"""
    def plume(c, q):
        a = math.radians(-24); X = c.P[:, 0] * math.cos(a) + c.P[:, 2] * math.sin(a); Z = -c.P[:, 0] * math.sin(a) + c.P[:, 2] * math.cos(a); w = 0.0052 * q["size"]; Q = np.stack([X / (w * 4.6), c.P[:, 1] / w, Z / w], 1).astype(F); Q += (0.25 * np.stack([D.threaded(lambda s: D.vnoise(Q[s] * 0.6, 120 + i), c.n) for i in range(3)], 1)).astype(F); f1, f2, k = D.threaded(lambda s: D.worley(Q[s], 124), c.n); w2 = 0.0016 * q["size"]; Q2 = np.stack([X / (w2 * 9), c.P[:, 1] / w2, Z / w2], 1).astype(F); st = D.threaded(lambda s: D.fbm(Q2[s], 2, 126), c.n); return f1, np.clip((f2 - f1) * 1.6, 0, 1), k, st
    def pat(c, col, q): col = mixc(col, face, 0.75 * q["hd"] * ss(0.3, -0.2, (c.P @ c.A.hf.v(-1, 0, 0).astype(F)) - float(np.dot(c.A.hf.p(6), c.A.hf.v(-1, 0, 0))) )); return col
    def zn(c, col, rg, h, q):
        nose = (c.P - c.A.hf.p(8.5).astype(F)) @ c.A.hf.v(1, 0, 0).astype(F); hd = q["hd"]; bare = np.clip(hd * ss(-3.0, 1.5, nose) + ss(0.35, 0.8, c.share("meta", "foot", "hand")) + 0.7 * ss(0.5, 0.95, c.share("shin")) * ss(0.36 * c.A.leg_len, 0.22 * c.A.leg_len, c.P[:, 2]), 0, 1) if True else 0; m = (1 - bare) * (1 - mouth(c)); f1, dm, k, st = plume(c, q); a = col * (1 + 0.34 * (k - 0.5) + 0.20 * st)[:, None]; b = ss(0.45, 0.6, k + 0.2 * q["mid"]) * ss(-0.5, 0.1, q["v"]); a = mixc(a, bar, 0.42 * b); a = mixc(a, bar, 0.24 * ss(0.35, 0.05, dm)); a = mixc(a, back, 0.5 * hd); tl = c.share("tail") * bands(c, c.s, 0.045 * q["size"], 0.5, 128, 0.1, 0.25); a = mixc(a, bar, 0.7 * tl); return mixc(col, a, m), rg * (1 - m) + gloss * m, h * (1 - m) + m * 0.0014 * q["size"] * (0.6 * dm + 0.6 * st)
    def vane(c, tg, q):
        al = c.par[:, 0]; ac = np.abs(np.cos(2 * math.pi * c.par[:, 1])); pid = (c.pid * 0.618) % 1.0; brb = np.sin((al * 70 + 9 * ac + 3 * pid)) * 0.5 + 0.5; base = {"featherW": quill, "featherT": quill, "featherC": flank, "featherB": back, "featherH": crestc}[tg]; a = c.fill(base) * (1 + 0.30 * (pid - 0.5))[:, None]
        if tg in ("featherW", "featherT"): a = mixc(a, bar, 0.78 * ss(0.1, 0.35, np.sin(al * 22 + 2 * pid) + 0.4 * q["mid"])); a = mixc(a, tipc, ss(0.82, 0.93, al))
        elif tg == "featherB": a = mixc(c.fill(back), flank, 0.10 + 0.30 * pid) * (0.92 + 0.25 * (pid - 0.5))[:, None]; a = mixc(a, bar, 0.45 * ss(0.55, 0.92, al))
        elif tg == "featherC": a = mixc(a, tipc, 0.6 * ss(0.75, 0.95, al))
        else: a = mixc(a, bar, ss(0.6, 0.95, al))
        sh = ss(0.12, 0.03, ac) * ss(0.98, 0.7, al); a = mixc(a, "#C9B99A", 0.4 * sh); a *= (0.88 + 0.16 * brb)[:, None]; return a, np.full(c.n, gloss - 0.08, F), (0.0010 * q["size"] * (0.35 * brb + 0.9 * sh)).astype(F)
    return coat(back, flank, belly, pattern=pat, zones=zn, feather=vane, mottle=0.12, sizes=(0.8, 0.9, 1.3), fold=0.25, slit=True, **kw)


def ptera(fur, furd, belly, face, crest, beak, wing, wingu, edge, **kw):
    """a gannet's: a pale downy body, the wings dark above and light below, stiffened by fibres that fan from the finger to the trailing edge"""
    def pat(c, col, q): return mixc(col, face, 0.8 * q["hd"])
    def zn(c, col, rg, h, q):
        w = 0.0035 * 160; Q = np.stack([c.P[:, 0] / (w * 5), c.P[:, 1] / w, c.P[:, 2] / (w * 2)], 1).astype(F); st = D.threaded(lambda s: D.fbm(Q[s], 3, 141), c.n); arm = c.share("forearm", "hand", "wing"); m = np.clip(1 - 1.2 * c.share("jaw", "meta", "foot", "forearm", "hand", "wing", "shin") - ss(0.4, 0.8, c.z("beak")) - ss(0.4, 0.8, c.z("crest")), 0, 1) * (1 - mouth(c)); a = col * (1 + 0.32 * st)[:, None]; a = mixc(a, furd, 0.45 * ss(0.1, 0.6, st + 0.5 * q["mid"]) * ss(-0.4, 0.4, q["v"])); col = mixc(col, a, m); h = h * (1 - m) + m * 0.32 * st; rg = rg * (1 - m) + 0.88 * m; col = mixc(col, wing, 0.85 * ss(0.4, 0.9, arm))
        k = ss(0.3, 0.7, c.z("crest")); u = c.P @ c.A.hf.v(-0.9, 0, 0.4).astype(F); lo, hi = np.percentile(u[k > 0.5], (1, 99)); t = np.clip((u - lo) / (hi - lo), 0, 1); b = mixc(c.fill(crest[0]), crest[1], ss(0.35, 0.75, t + 0.12 * q["mid"])); b = mixc(b, crest[2], bands(c, u, 26, 0.6, 144, 0.55, 0.25)); col, h = zone_paint(c, col, h, k, b, 0.08 * q["mid"], q); return col, rg - 0.15 * k, h
    def sheet(c, tg, q):
        x, y = c.par[:, 0], c.par[:, 1]; fan = np.sin((x * 9 + 0.5 * y * (1 - x)) * 2 * math.pi * 7 + 1.5 * q["mid"]) * 0.5 + 0.5; ve = c.ridged(26, 4, 147, st=(1, 0.6, 1)); v = ss(0.80, 0.95, ve); up = tg.endswith("U"); a = c.fill(wing if up else wingu) * (1 + 0.22 * q["mid"] + 0.10 * q["big"])[:, None]; a = mixc(a, fur, 0.45 * ss(0.22, 0.02, x) * (1 - 0.5 * y)); a = mixc(a, edge, 0.75 * ss(0.80, 0.98, y + 0.05 * q["mid"]) + 0.25 * ss(0.12, 0.0, y)); a = mixc(a, edge, 0.35 * v); a *= (0.92 + 0.14 * fan)[:, None]; return a, 0.62 + 0.10 * q["fine"], (0.05 * fan + 0.10 * v + 0.10 * q["mid"]).astype(F)
    return coat(fur, fur, belly, pattern=pat, zones=zn, sheet=sheet, beak=beak, mottle=0.08, fold=0.2, sizes=(0.7, 0.8, 1), **kw)


H1, H2 = ("#8A7A60", "#2E2822"), ("#B0A488", "#4A4034")
stego_a = stego("#3E4030", "#7E7850", "#BFB58A", "#2F2E22", ("#6E5236", "#A2512C", "#2C1D16"), horn=H2, claw=H1, beak=("#4E4636", "#2A251E"), iris="#C89030")
stego_b = stego("#4A3324", "#A07A4C", "#D2BC8E", "#5A3A26", ("#8C7A5A", "#3F7F84", "#1E2E34"), horn=H2, claw=H1, beak=("#5A4A38", "#2E261E"), iris="#D8B040")
anky_a = anky("#3C3022", "#7A6242", "#B09A70", ("#5E4E36", "#A08A62"), ("#6A583C", "#A8946A"), sizes=(1, 3.0, 1), horn=("#7A6848", "#B8A67C"), claw=H1, iris="#B06A20")
anky_b = anky("#2E3630", "#5C6852", "#A3A382", ("#54402F", "#94694A"), ("#57483A", "#8E7656"), sizes=(1, 3.0, 1), horn=("#6A5240", "#A8845E"), claw=H1, iris="#D0A838")
para_a = para("#5A3422", "#A06A3C", "#DCC79A", "#E3CFA0", ("#C2622A", "#3A2018", "#E0B050"), claw=H1, beak=("#5E5342", "#2C261F"), iris="#C88A28")
para_b = para("#26383C", "#5E7C78", "#C2C8AE", "#A9C0B0", ("#2F6F86", "#D9B24A", "#B23A2A"), claw=H1, beak=("#5A5648", "#2B2924"), iris="#E0A030")
galli_a = galli("#4A3A2A", "#A88A60", "#E6D9BC", "#C99E7C", "#6E7F88", "#2E241A", claw=H1, beak=("#6A5E4C", "#332C24"), iris="#C0661C")
galli_b = galli("#2A2A2C", "#77716A", "#E4E0D6", "#B9908A", "#A44A3A", "#17171A", claw=H1, beak=("#544C44", "#26221E"), iris="#D8A028")
brachio_a = brachio("#5A5B54", "#8B8672", "#C2B796", "#4E4A40", "#C4B890", "#B08A62", claw=H2, iris="#7A4A1C")
brachio_b = brachio("#4C5236", "#8E8452", "#CDBE8C", "#4B3A26", "#C9B878", "#A8583A", claw=H2, iris="#A06A20")
rex_a = hunter("#2F251B", "#7A5C3A", "#C2A878", "#231A13", "#4A3626", "#A8401E", 0.055, 0.8, claw=H1, iris="#E0962A", feature=0.42, sizes=(1, 1.15, 1), scute=None, slit=False, tooth=("#7E6238", "#DCCFA8"))
rex_b = hunter("#23282A", "#5E645E", "#B4B09C", "#15191B", "#34393A", "#7E8F9A", 0.07, 0.7, claw=H1, iris="#D8C040", feature=0.42, sizes=(1, 1.15, 1), tooth=("#7E6238", "#DCCFA8"))
allo_a = hunter("#4A241A", "#96573A", "#D8B98C", "#2A1510", "#5E3020", "#D07828", 0.042, 0.8, crest=crest_two("#B83A20", "#3A1410", "#E08A3A"), claw=H1, iris="#F0B030", feature=0.2, slit=True)
allo_b = hunter("#2E3A28", "#6E7A4C", "#CFCB9C", "#1E2619", "#3E4A30", "#C8A030", 0.05, 0.75, spot=(0.026, 0.62), crest=crest_two("#C89A2C", "#2E2614", "#E8CF70"), claw=H1, iris="#E8D040", feature=0.2, slit=True)
dilo_a = hunter("#4E5A24", "#93964A", "#E0D9A0", "#1D2210", "#5A6A2A", "#C03A20", 0.05, 0.85, spot=(0.021, 0.7), crest=crest_two("#C23420", "#1E1410", "#EE9A34"), claw=H1, iris="#F0A020", slit=True)
dilo_b = hunter("#5C4630", "#B79868", "#E8D8B0", "#33251A", "#7A5C3C", "#2A8C92", 0.036, 0.75, crest=crest_two("#2A8792", "#16282E", "#E2C45C"), claw=H1, iris="#E8E060", slit=True)
spino_a = spino("#25363A", "#5B7470", "#C6C2A0", "#1A2628", "#30444A", "#C25A28", ("#6E6A54", "#BE4A24", "#1C2022"), crest_two("#B8482A", "#2A1A16", "#E09A44"), step=0.048, amount=0.7, claw=H1, iris="#E8B838", feature=0.3, slit=True)
spino_b = spino("#3E3A22", "#8A7E4E", "#D8CC98", "#26220F", "#544C2C", "#C89A30", ("#A8843E", "#2E2A1C", "#E2C878"), crest_two("#C08A2C", "#33260F", "#E8CC78"), step=0.04, amount=0.75, claw=H1, iris="#D8D050", feature=0.3, slit=True)
raptor_a = raptor("#4A3322", "#8E6840", "#E2D2AE", "#251810", "#7A5A3A", "#5E4632", "#B4602A", "#E8DCC0", claw=("#3A332C", "#15120F"), iris="#E8A020", beak=H1)
raptor_b = raptor("#181A20", "#343A48", "#8E8A88", "#0C0D11", "#232A3C", "#3A3230", "#A62E22", "#D8D4CC", gloss=0.5, claw=("#3A332C", "#15120F"), iris="#F0D840", beak=H1)
compy_a = hunter("#2E4A22", "#7A8E40", "#E2DDA4", "#1C2E14", "#3E5A26", "#D8A030", 0.05, 0.7, claw=H1, iris="#E07A20", sizes=(1.5, 1.5, 1.5), fold=0.6)
compy_b = hunter("#5A3A26", "#B08454", "#EAD8B0", "#33201A", "#7A4E30", "#3E8A8E", 0.036, 0.8, claw=H1, iris="#E8C030", sizes=(1.5, 1.5, 1.5), fold=0.6)
ptera_a = ptera("#CDBB9C", "#8A7050", "#EADFC6", "#A98455", ("#C8542A", "#7A2018", "#2A1A16"), ("#C89A5A", "#4A3626"), "#5A4433", "#B0906C", "#2A1F18", claw=H1, iris="#D8A030")
ptera_b = ptera("#7A5C42", "#453226", "#CDB894", "#5E4636", ("#D8A83A", "#2E5E78", "#1C2A34"), ("#8A7A62", "#33291F"), "#8E6A48", "#C2A47C", "#3A2A1E", claw=H1, iris="#E8D050")

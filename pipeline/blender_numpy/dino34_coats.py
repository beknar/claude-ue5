"""dino34_coats.py: the coats of dino34.py's animals, from a kind's `coat` in dinos34.json: c [back, flank, belly] colours, m the markings', a the accent's (a crest,
a frill, plates, a sail, the face), a2 its second; pat one of PAT's, step (a share of the animal's length), amount; face: how much of the head takes `f`;
plume: the skin painted as feathers. What every hide has (scales, folds, the mouth, the eyes, horn) is dino32_coats.coat's."""
import math
import numpy as np
import dino32_sdf as D
from dino32_skin import hexc, ss, mixc
from dino32_coats import coat, bands, spots, zone_paint, mouth

F = np.float32


def bars(c, q, o): return bands(c, c.s + o.get("tilt", 0.22) * c.P[:, 2] + 0.5 * o["st"] * q["mid"], o["st"], o.get("wob", 1.2), 91, o.get("th", 0.25), 0.22) * ss(-0.65, 0.05, q["v"])


def lines(c, q, o):
    """stripes that run from the head to the tail, one dark and one pale edge"""
    y = c.th + 0.035 * q["mid"]; w = o.get("w", 0.055); b = np.zeros(c.n, F)
    for at in o.get("at", (0.0, 0.26, 0.42)): b = np.maximum(b, ss(w, w * 0.55, np.abs(y - at)))
    return b


def saddle(c, q, o):
    """great dark patches over the back, their edges torn, pale between"""
    b = bands(c, c.s, o["st"] * 2.2, 1.0, 93, 0.05, 0.3); return b * ss(-0.25, 0.25, q["v"] + 0.30 * q["mid"])


def patches(c, q, o):
    """a giraffe's: cells with pale seams"""
    Q = c.P / (o["st"] * 1.25); f1, f2, k = D.threaded(lambda s: D.worley(Q[s] + 0.35 * np.stack([D.vnoise(Q[s] * 1.7, 80 + i) for i in range(3)], 1), 81), c.n); return ss(0.07, 0.20, f2 - f1 + 0.04 * q["mid"]) * (0.55 + 0.45 * k) * ss(-0.75, -0.1, q["v"])


def dots(c, q, o): b, f1, k = spots(c, o["st"], 91, 0.24, 0.38, o.get("keep", 0.75)); return b * ss(-0.65, 0.05, q["v"])
def rings(c, q, o): b, f1, k = spots(c, o["st"] * 1.5, 92, 0.34, 0.47, o.get("keep", 0.75)); return b * (0.25 + 0.75 * ss(0.17, 0.28, f1)) * ss(-0.65, 0.05, q["v"])
def mottled(c, q, o): return ss(0.02, 0.34, 0.7 * c.noise(o["st"] * 1.4, 4, 95) + 0.4 * q["mid"]) * ss(-0.8, 0.1, q["v"])
def half(c, q, o): return ss(-0.02, 0.10, q["v"] - o.get("cut", 0.12) + 0.20 * c.noise(o["st"], 3, 97))      # (a badger's: the upper half the markings', a torn edge)
def broken(c, q, o): return bars(c, q, o) * ss(-0.12, 0.12, c.noise(o["st"] * 0.8, 3, 98) + 0.10)
def tiger(c, q, o): b = bars(c, q, dict(o, th=0.45)); return b * ss(0.9, 0.2, np.abs(q["v"] - 0.15))
def plain(c, q, o): return np.zeros(c.n, F)


PAT = dict(bars=bars, lines=lines, saddle=saddle, patches=patches, dots=dots, rings=rings, mottled=mottled, half=half, broken=broken, tiger=tiger, plain=plain)


def plume(c, q, w0=0.0050):
    """the skin as small overlapping feathers: their middles, each one's number, their barbs"""
    a = math.radians(-24); X_ = c.P[:, 0] * math.cos(a) + c.P[:, 2] * math.sin(a); Z = -c.P[:, 0] * math.sin(a) + c.P[:, 2] * math.cos(a); w = max(w0 * q["size"], 3.0 * c.px); Q = np.stack([X_ / (w * 4.0), c.P[:, 1] / w, Z / w], 1).astype(F); Q += (0.25 * np.stack([D.threaded(lambda s: D.vnoise(Q[s] * 0.6, 120 + i), c.n) for i in range(3)], 1)).astype(F); f1, f2, k = D.threaded(lambda s: D.worley(Q[s], 124), c.n); w2 = max(0.0016 * q["size"], 1.6 * c.px); Q2 = np.stack([X_ / (w2 * 8), c.P[:, 1] / w2, Z / w2], 1).astype(F); return np.clip((f2 - f1) * 1.6, 0, 1), k, D.threaded(lambda s: D.fbm(Q2[s], 2, 126), c.n)


def make(p):
    o = dict(p["coat"]); back, flank, belly = o["c"]; m, a = o.get("m", back), o.get("a", flank); a2 = o.get("a2", m); f = o.get("f", back); amt = o.get("amount", 0.75); bare = o.get("bare", m if o.get("plume") else flank); step = o.get("step", 0.045)

    def pattern(c, col, q):
        o["st"] = step * q["size"]; b = PAT[o.get("pat", "bars")](c, q, o) * (1 - 0.85 * q["hd"]); col = mixc(col, m, amt * b * (1 - 0.55 * q["lb"]))
        if o.get("pat") == "patches": col = mixc(col, o.get("seam", belly), 0.30 * (1 - ss(0.0, 0.3, b)) * ss(-0.4, 0.1, q["v"]) * (1 - q["lb"]) * (1 - q["hd"]))
        if o.get("limb_bars", 0): col = mixc(col, m, o["limb_bars"] * bands(c, c.P[:, 2] + 0.3 * c.P[:, 0], step * 0.62 * q["size"], 1.1, 95, 0.30, 0.3) * q["lb"] * ss(-0.5, 0.4, q["out"]))
        if o.get("tail_bars", 0): t = c.share("tail"); col = mixc(col, m, o["tail_bars"] * bands(c, c.s, o.get("tail_step", 0.05) * q["size"], 0.5, 44, 0.05, 0.25) * ss(0.35, 0.9, t))
        if o.get("tail_tip"): col = mixc(col, o["tail_tip"], ss(0.55, 0.85, c.share("tail_05", "tail_06")))
        if o.get("neck"): n = c.share("neck") + (q["hd"] if o.get("hood") else 0); col = mixc(col, o["neck"], 0.85 * ss(0.35, 0.85, n + 0.15 * q["mid"]) * (0.35 + 0.65 * ss(0.6, -0.4, q["v"]) if o.get("throat") else 1.0))
        if o.get("sock"): col = mixc(col, o["sock"], 0.85 * ss(0.3, 0.8, c.share("meta", "foot", "wrist", "hand") + 0.1 * q["mid"]))
        if o.get("back_line"): col = mixc(col, o["back_line"], 0.8 * ss(0.075, 0.035, c.th + 0.02 * q["mid"]) * (1 - q["hd"]) * (1 - q["lb"]))
        up = ss(-0.3, 0.5, c.N @ c.A.hf.v(0, 0, 1).astype(F)); col = mixc(col, f, q["hd"] * np.clip(o.get("face", 0.5) * (0.35 + 0.65 * up) * (0.85 + 0.4 * q["mid"]), 0, 1)); return col

    def zones(c, col, rg, h, q):
        A = c.A; hz = A.hf; size = q["size"]
        if o.get("plume"):                                                 # feathered: all but the snout, the shins and the hands
            bk = c.share("meta", "foot", "hand"); nose = (c.P - hz.p(o.get("bare_from", 46)).astype(F)) @ hz.v(1, 0, 0).astype(F) / (10 * A.k_head * getattr(A, "grown", 1.0)); br = np.clip(q["hd"] * ss(-1.0, 0.6, nose) + ss(0.35, 0.8, bk) + 0.7 * ss(0.5, 0.95, c.share("shin")) * ss(0.36 * A.leg_len, 0.22 * A.leg_len, c.P[:, 2]) + (ss(0.5, 0.95, c.share("neck_02", "neck_03", "head")) if o.get("bare_neck") else 0) + (ss(0.5, 0.9, c.share("jaw"))), 0, 1); wz = c.z("wing"); wz = ss(0.3, 0.7, wz) if np.ndim(wz) else 0.0; br = br * (1 - wz); col = mixc(col, o.get("wing_c", back), wz); k_ = (1 - br) * (1 - mouth(c)); dm, k, st = plume(c, q); col = mixc(col, bare, 0.75 * br * (1 - 0.3 * q["mid"])); x = col * (1 + 0.34 * (k - 0.5) + 0.22 * st)[:, None]; x = mixc(x, m, 0.22 * ss(0.35, 0.05, dm)); col = mixc(col, x, k_); rg = rg * (1 - k_) + 0.84 * k_; h = h * (1 - k_) + k_ * 0.0013 * size * (0.6 * dm + 0.6 * st)
        e = A.eyes[0]                                                      # the brow or the cheek in the accent's colour
        if o.get("brow", 0.5): y = c.P.copy(); y[:, 1] = np.abs(y[:, 1]); r = e[2]; d = y - e[0].astype(F); g = np.hypot(d @ hz.v(1, 0, 0).astype(F) / 4.0, (d @ hz.v(0, 0, 1).astype(F) - 1.5 * r) / 1.4) / r; col = mixc(col, a, o.get("brow", 0.5) * ss(1.15, 0.5, g + 0.45 * q["mid"]) * ss(0.4, 0.8, q["hd"]) * (c.tag == "skin"))
        z = c.z("crest")
        if z.max() > 0.3: k = ss(0.3, 0.7, z); r = c.ridged(0.014 * size, 3, 101, st=(1.6, 1, 0.5)); t = 0.5 + 0.5 * np.clip(c.noise(0.05 * size, 3, 104) * 1.4, -1, 1); x = mixc(c.fill(a), a2, ss(0.55, 0.85, t) if o.get("crest", "blotch") == "blotch" else bands(c, c.P @ hz.v(-0.9, 0, 0.45).astype(F), 0.030 * size, 0.5, 47, 0.0, 0.25)); col, h = zone_paint(c, col, h, k, x, 0.0006 * size * r, q); rg = rg - 0.08 * k
        z = c.z("sail")
        if z.max() > 0.3 and hasattr(A, "sail_x"):                          # its foot the back's, its rim dark, a row of ovals or bands between
            X_ = A.sail_x * getattr(A, "grown", 1.0); x0 = c.P[:, 0]; tp, bt = np.interp(x0, X_[:, 0], X_[:, 1]), np.interp(x0, X_[:, 0], X_[:, 2]); t = np.clip((c.P[:, 2] - bt) / np.maximum(tp - bt, 0.02 * size), 0, 1.1); k = ss(0.35, 0.75, z) * ss(-0.05, 0.25, t); r = c.ridged(0.012 * size, 3, 111, st=(1.3, 1, 0.4)); x = mixc(c.fill(flank), a, ss(0.05, 0.45, t)); cs = 0.062 * size
            if o.get("sail", "ovals") == "ovals": cell = ((x0 + 0.1 * c.P[:, 2] + 0.006 * size * q["mid"]) / cs) % 1 - 0.5; e2 = np.hypot(cell / 0.38, (t - 0.60) / 0.26) + 0.12 * q["mid"]; x = mixc(x, a2, 0.9 * ss(1.02, 0.80, e2))
            else: x = mixc(x, a2, 0.85 * bands(c, x0, 0.05 * size, 0.6, 112, 0.1, 0.25) * ss(0.1, 0.4, t))
            x = mixc(x, m, 0.8 * ss(0.84, 0.98, t + 0.05 * q["mid"])); x *= (1 + 0.25 * (r - 0.7))[:, None]; col, h = zone_paint(c, col, h, k, x, 0.0006 * size * r, q)
        z = c.z("frill")
        if z.max() > 0.3:
            L = A.frill; s = getattr(A, "grown", 1.0); k = ss(0.3, 0.7, z); d = c.P - (L["o"] * s).astype(F); u = d @ L["d"].astype(F) / (L["L"] * s); y = np.abs(c.P[:, 1]) / (L["W"] * s); fr = ss(-0.1, 0.4, c.N @ L["n"].astype(F)); x = mixc(c.fill(flank), a, 0.55 + 0.3 * q["mid"]); fk = o.get("frill", "eyes")
            if fk == "eyes": e2 = np.hypot((u - 0.55) / 0.27, (y - 0.50) / 0.21) + 0.22 * q["mid"]; x = mixc(x, a2, 0.85 * ss(1.0, 0.84, e2) * fr); x = mixc(x, "#2A1A14", 0.55 * ss(0.62, 0.30, e2) * fr); x = mixc(x, belly, 0.5 * ss(1.18, 1.06, e2) * ss(0.98, 1.06, e2) * fr)
            elif fk == "rays": g = np.arctan2(y, np.maximum(u, 0.01) * 1.2); x = mixc(x, a2, 0.85 * ss(-0.1, 0.35, np.sin(g * 14 + 1.2 * q["mid"])) * ss(0.12, 0.35, np.hypot(u, y)) * fr)
            elif fk == "bands": x = mixc(x, a2, 0.85 * ss(-0.1, 0.35, np.sin(np.hypot(u, 0.8 * y) * 24 + 1.0 * q["mid"])) * fr)
            else: x = mixc(x, a2, 0.8 * ss(0.72, 0.98, np.maximum(u, y) + 0.08 * q["mid"]))
            rays = c.ridged(0.012 * size, 3, 44, st=(0.25, 1, 0.25)); col = mixc(col, x * (1 - 0.25 * q["Gv"] + 0.12 * (q["K"] - 0.5) + 0.12 * rays - 0.1)[:, None], k); h = h * (1 - 0.35 * k) + k * 0.0010 * size * (rays - 0.5)
        z = c.z("club")
        if z.max() > 0.3: k = ss(0.3, 0.7, z); kn = c.noise(0.012 * size, 4, 61); pit = ss(0.35, 0.75, c.noise(0.006 * size, 3, 63)); col = mixc(col, mixc(c.fill(o.get("bone", "#8A7652")), "#4E4230", ss(0.4, -0.4, kn)) * (1 - 0.35 * pit)[:, None], k); h = h * (1 - k) + k * 0.0020 * size * (kn - 0.6 * pit)
        return col, rg, h

    def pl(c, q):
        al = c.par[:, 0]; ed = np.abs(np.cos(2 * math.pi * c.par[:, 1])); v = c.ridged(0.030 * q["size"], 3, 52, st=(1.5, 1, 0.45)); x = mixc(c.fill(flank), a, ss(0.05, 0.42, al + 0.12 * q["mid"]) * (0.7 + 0.3 * v)); rim = np.maximum(ss(0.74, 0.97, al + 0.10 * q["mid"]), ss(0.80, 1.0, ed + 0.08 * q["mid"]) * ss(0.1, 0.4, al)); x = mixc(x, a2, 0.85 * rim); x *= (1 + 0.30 * (v - 0.75) + 0.10 * q["fine"])[:, None]; return x, 0.55 + 0.08 * q["fine"], (0.0016 * q["size"] * v + 0.0004 * q["size"] * q["fine"]).astype(F)

    def vane(c, tg, q):
        al = c.par[:, 0]; ac = np.abs(np.cos(2 * math.pi * c.par[:, 1])); pid = (c.pid * 0.618) % 1.0; brb = np.sin((al * 70 + 9 * ac + 3 * pid)) * 0.5 + 0.5; v1, v2, v3 = (o.get("vane") or [m, back, belly]); x = c.fill({"featherW": v1, "featherT": o.get("fan", v1), "featherC": flank, "featherB": back, "featherH": a, "featherQ": o.get("quill", m)}.get(tg, back)) * (1 + 0.30 * (pid - 0.5))[:, None]
        if tg in ("featherW", "featherT"): x = mixc(x, v2, 0.80 * ss(0.1, 0.35, np.sin(al * 20 + 2 * pid) + 0.4 * q["mid"]) if o.get("vane_bars", True) else 0.0 * al); x = mixc(x, v3, ss(0.80, 0.92, al))
        elif tg == "featherB": x = mixc(x, flank, 0.15 + 0.4 * pid); x = mixc(x, m, 0.45 * ss(0.55, 0.92, al))
        elif tg == "featherC": x = mixc(x, v3, 0.6 * ss(0.75, 0.95, al))
        else: x = mixc(x, a2, ss(0.55, 0.92, al))
        sh = ss(0.12, 0.03, ac) * ss(0.98, 0.7, al); x = mixc(x, "#C9B99A", 0.4 * sh); x *= (0.88 + 0.16 * brb)[:, None]; return x, np.full(c.n, 0.72, F), (0.0010 * q["size"] * (0.35 * brb + 0.9 * sh)).astype(F)

    def sheet(c, tg, q):
        """a wing's hide: stiff fibres fanned to its hind edge, darker there; its under side paler"""
        x, y = c.par[:, 0], c.par[:, 1]; fan = np.sin((x * 9 + 0.5 * y * (1 - x)) * 2 * math.pi * 7 + 1.5 * q["mid"]) * 0.5 + 0.5; v = ss(0.80, 0.95, c.ridged(0.16 * q["size"], 4, 147, st=(1, 0.6, 1))); w0, w1, w2 = o.get("wing", [back, flank, m]); r = c.fill(w0 if tg.endswith("U") else w1) * (1 + 0.22 * q["mid"] + 0.10 * q["big"])[:, None]; bd = o.get("wing_bars", 0); r = mixc(r, a, bd * ss(0.2, 0.45, np.sin(y * 17 + 2 * q["mid"])) * ss(0.25, 0.5, x)) if bd else r; r = mixc(r, w2, 0.75 * ss(0.80, 0.98, y + 0.05 * q["mid"]) + 0.25 * ss(0.12, 0.0, y) + 0.5 * o.get("wing_tip", 0) * ss(0.70, 0.86, x)); r = mixc(r, w2, 0.35 * v); r *= (0.92 + 0.14 * fan)[:, None]; return r, 0.62 + 0.10 * q["fine"], (0.0004 * q["size"] * (fan + 2 * v + 2 * q["mid"])).astype(F)
    H1 = ("#8A7A60", "#2E2822"); kw = dict(beak=o.get("beak", ("#5A4F40", "#2C2621")), horn=o.get("horn", ("#A39677", "#3C352B")), claw=o.get("claw", H1), iris=o.get("iris", "#D8A030"), slit=o.get("slit", False), feature=o.get("feature", 0.0), sizes=tuple(o.get("sizes", (1, 1, 1))), fold=o.get("fold", 0.9 if not o.get("plume") else 0.25), mottle=o.get("mottle", 0.14), limb=o.get("limb"), line=tuple(o.get("line", (0.15, -0.55))), scute=o.get("scute", ("#5E4E36", "#A08A62")), dust=o.get("dust", "#8C7A5E"), tongue=o.get("tongue", "#80443E"))
    if p["head"]["type"] == "gull": kw["flesh"] = "#7A3A30"
    return coat(back, flank, belly, pattern=pattern, zones=zones, plate=pl, feather=vane, sheet=sheet, **kw)

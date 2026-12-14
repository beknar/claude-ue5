"""Dynamic resolution near the town squares, measured (the user's of 2026-12-13, docs/square_dynres_plan.md): reads the square map's
A/B lines (RD/RDSquareFps.cpp with -RDSquareMapAB and -RDSquareMapShares; pipeline/square_fps.ps1 -AB keeps them in
claude_ue5/SourceArt/perf16/squarefps_<label>.txt) and its pictures (-RDSquareMapShots), and writes the report.

    python square_dynres_doc.py <out.md> <pictures out dir> <file> [<file> ...] [--shots <dir>] [--limit 30]

Each way of each point is read under several modes in turn: "off" (the rule off: the static share), "on" (rd.SquareDynRes 1, the engine's
controller under its budget) and "s<n>" (rd.SquareDynRes 2 with rd.SquareDynResFix <n>: the rule's least and most pinned to n %). Each
way is read off, on, off by default (-RDSquareMapModes) and the two "off" readings averaged, so a drift in the session falls on both sides. A point's frame rate is its worst way, as in square_fps_doc.py; the
gains are paired: each way's "on" against its own "off". The pictures: for each city and way one crop at 100 % of the same place in every
mode, side by side, and the mean gradient magnitude of the luminance (a sharpness figure: lower is softer) of the whole picture and the
crop. Needs numpy and Pillow."""
import sys, os, math, glob, collections
import numpy as np
from PIL import Image, ImageDraw, ImageFont


def parse(files):
    ab = collections.defaultdict(lambda: collections.defaultdict(list))   # (city, hour) -> (x, y, yaw) -> [row]
    pts = {}                                                              # (city, hour) -> (x, y) -> in square
    dynout = []; shots = []; info = []; step = None
    for fn in files:
        for ln in open(fn, encoding="utf-8", errors="replace"):
            p = ln.rstrip("\n").split("|")
            if len(p) < 2 or p[0] != "sqmap": continue
            k = p[1]
            if k == "info":
                info.append((os.path.basename(fn), p[2:]))
                words = p[-1].split()
                if "step" in words:
                    try: step = float(words[words.index("step") + 1])
                    except (ValueError, IndexError): pass
            elif k == "ab" and len(p) >= 21:
                c = (p[2], p[3]); x, y = round(float(p[5]), 1), round(float(p[6]), 1)
                row = {"mode": p[8], "fps": float(p[9]), "p95": float(p[10]), "game": float(p[11]), "draw": float(p[12]), "gpu": float(p[13]),
                       "frames": int(p[14]), "status": p[15], "dmean": float(p[16]), "dmin": float(p[17]), "n10": float(p[18]),
                       "insq": int(p[19]), "order": int(p[20]), "met": int(p[21]) if len(p) > 21 else 1}
                ab[c][(x, y, int(p[7]))].append(row)
                pts.setdefault(c, {})[(x, y)] = row["insq"]
            elif k == "dynout" and len(p) >= 8:
                dynout.append({"city": p[2], "hour": p[3], "x": float(p[4]), "y": float(p[5]), "status": p[6], "drawn": float(p[7]),
                               "holds": int(p[8]) if len(p) > 8 else -1, "parked": int(p[9]) if len(p) > 9 else -1})
            elif k == "shot" and len(p) >= 8:
                shots.append({"city": p[2], "hour": p[3], "yaw": int(p[4]), "mode": p[5], "file": p[6], "drawn": float(p[7])})
    return info, ab, pts, dynout, shots, step


def way_means(rows, unmet=None):
    """mode -> the way's reading (the two offs averaged). A fixed share whose mode never took (met 0) is left out and counted in unmet; an
    "on" reading where the rule did not hold is kept (that is the rule at that place: past its band) and its "met" says so"""
    by = collections.defaultdict(list)
    for r in rows:
        if r["mode"].startswith("s") and not r["met"]:
            if unmet is not None: unmet[r["mode"]] += 1
            continue
        by[r["mode"]].append(r)
    out = {}
    for m, rs in by.items():
        out[m] = {f: sum(r[f] for r in rs) / len(rs) for f in ("fps", "p95", "game", "draw", "gpu", "n10")}
        for f in ("dmean", "dmin"):   # (a reading with no drawn frame writes -1: left out, not averaged in)
            v = [r[f] for r in rs if r[f] > 0]
            out[m][f] = sum(v) / len(v) if v else -1.0
        out[m]["met"] = min(r["met"] for r in rs)
        out[m]["n"] = len(rs); out[m]["status"] = ",".join(sorted(set(r["status"] for r in rs)))
        out[m]["spread"] = (max(r["fps"] for r in rs) - min(r["fps"] for r in rs)) if len(rs) > 1 else 0.0
    return out


def mode_order(modes):
    def key(m):
        if m == "off": return (0, 0)
        if m == "on": return (1, 0)
        if m.startswith("s"):
            try: return (2, -float(m[1:]))
            except ValueError: pass
        if m == "away": return (3, 0)
        if m == "awayoff": return (3, 1)
        return (4, 0)
    return sorted(modes, key=key)


def fmt(v, d=1):
    return "-" if v is None or (isinstance(v, float) and math.isnan(v)) else f"{v:.{d}f}"


def sharpness(a):
    """mean gradient magnitude of the luminance (0-255 scale)"""
    g = a[..., :3].astype(np.float64) @ np.array([0.2126, 0.7152, 0.0722])
    gx = np.diff(g, axis=1)[:-1, :]; gy = np.diff(g, axis=0)[:, :-1]
    return float(np.mean(np.hypot(gx, gy)))


def crops_for(shots, shot_dir, out_dir, limit_px=360):
    """one picture a city and way: the same crop at 100 % in every mode, side by side; returns rows of sharpness figures"""
    rows = []
    groups = collections.defaultdict(dict)
    for s in shots: groups[(s["city"], s["hour"], s["yaw"])][s["mode"]] = s
    try: font = ImageFont.truetype("arial.ttf", 22)
    except OSError: font = ImageFont.load_default()
    for (city, hour, yaw), by in sorted(groups.items()):
        modes = mode_order(by.keys())
        imgs = {}
        for m in modes:
            fn = by[m]["file"]
            path = fn if os.path.isabs(fn) and os.path.exists(fn) else os.path.join(shot_dir or "", os.path.basename(fn))
            if not os.path.exists(path): continue
            imgs[m] = np.asarray(Image.open(path).convert("RGB"))
        if "off" not in imgs: continue
        h, w = imgs["off"].shape[:2]
        # (the crop: the busiest square of the off picture by its gradient, so it holds detail (a roof's edge, a stall's goods), among the
        #  squares that stayed the same: the square's people walk between the pictures, and a body come into one mode's crop read as that
        #  mode's sharpness (0.18 of off at 42 %, 0.74 at 35 %, in the first trial). A mode's crop is still where the mean difference of its
        #  picture from off's, both shrunk 16 times (the resolution's own softening is gone at that size), is under 4 grey levels. The crop
        #  is the one still in the most modes, then the busiest; a mode whose crop did not stay still (someone passed before the camera,
        #  the boom met a cart) is marked and left out of the summary)
        lum = lambda a: a[..., :3].astype(np.float64) @ np.array([0.2126, 0.7152, 0.0722])
        g = lum(imgs["off"])
        gm = np.zeros_like(g); gm[:-1, :-1] = np.hypot(np.diff(g, axis=1)[:-1, :], np.diff(g, axis=0)[:, :-1])
        k = 16; hs, ws = h // k, w // k
        small = lambda a: lum(a)[:hs * k, :ws * k].reshape(hs, k, ws, k).mean(axis=(1, 3))
        s_off = small(imgs["off"])
        diffs = {m: np.abs(small(a) - s_off) for m, a in imgs.items() if m != "off" and a.shape[:2] == (h, w)}
        best = None
        for cy in range(h // 20, h - h // 20 - limit_px + 1, limit_px // 6):
            for cx in range(w // 20, w - w // 20 - limit_px + 1, limit_px // 6):
                v = gm[cy:cy + limit_px, cx:cx + limit_px].mean()
                if v < 2.0: continue   # (sky or a plain wall: nothing to read softness on)
                dv = {m: float(d[cy // k:(cy + limit_px) // k, cx // k:(cx + limit_px) // k].mean()) for m, d in diffs.items()}
                key = (sum(1 for x in dv.values() if x < 4.0), v)
                if best is None or key > best[0]: best = (key, cx, cy, dv)
        if best is None: best = ((0, 0), (w - limit_px) // 2, (h - limit_px) // 2, {})
        _, cx, cy, crop_dv = best
        tiles = []
        for m in modes:
            if m not in imgs: continue
            a = imgs[m]
            if a.shape[:2] != (h, w): continue
            cr = a[cy:cy + limit_px, cx:cx + limit_px]
            rows.append({"city": city, "hour": hour, "yaw": yaw, "mode": m, "drawn": by[m]["drawn"], "sharp_all": sharpness(a), "sharp_crop": sharpness(cr),
                         "crop_moved": 0.0 if m == "off" else crop_dv.get(m, -1.0)})
            t = Image.fromarray(cr); d = ImageDraw.Draw(t)
            label = f"{m}" + (f" ({by[m]['drawn'] * 100:.0f} %)" if by[m]["drawn"] > 0 else "")
            d.rectangle([0, 0, 12 * len(label) + 12, 30], fill=(0, 0, 0)); d.text((6, 3), label, fill=(255, 255, 255), font=font)
            tiles.append(t)
        if not tiles: continue
        sheet = Image.new("RGB", (limit_px * len(tiles) + 4 * (len(tiles) - 1), limit_px), (0, 0, 0))
        for i, t in enumerate(tiles): sheet.paste(t, (i * (limit_px + 4), 0))
        name = f"{city.replace(' ', '_').lower()}_{hour}_{yaw}.jpg"
        sheet.save(os.path.join(out_dir, name), quality=90)
        for r in rows:
            if r["city"] == city and r["hour"] == hour and r["yaw"] == yaw: r["picture"] = name
    return rows


def main(argv):
    if len(argv) < 3: print(__doc__); return 2
    out_md, pic_dir = argv[0], argv[1]
    files = []; shot_dir = None; limit = 30.0; i = 2
    while i < len(argv):
        a = argv[i]
        if a == "--shots": shot_dir = argv[i + 1]; i += 2
        elif a == "--limit": limit = float(argv[i + 1]); i += 2
        else: files.append(a); i += 1
    info, ab, pts, dynout, shots, step = parse(files)
    step = step or 12.0
    # (the A/B's default modes are "on,away" since PR 2: switching the rule off slowed the GPU for up to 30 s and spoiled the readings after
    #  it, and the parked rule draws the static share as off does. With no "off" reading in the files the parked one is the baseline, named
    #  "off" in the tables below and said so)
    parked_base = not any(r["mode"] == "off" for c in ab.values() for rs in c.values() for r in rs)
    if parked_base:
        for c in ab.values():
            for rs in c.values():
                for r in rs:
                    if r["mode"] == "away": r["mode"] = "off"
        for s in shots:
            if s["mode"] == "away": s["mode"] = "off"
    os.makedirs(pic_dir, exist_ok=True)
    L = ["# Dynamic resolution near the town squares, measured", "",
         "Written by `pipeline/blender_numpy/square_dynres_doc.py` from the square map's A/B lines (`RD/RDSquareFps.cpp`, "
         "`-RDSquareMapAB`); the plan is [square_dynres_plan.md](square_dynres_plan.md).", "",
         *(["\"off\" in these tables is the parked rule (`rd.SquareDynResAway 1`: dynamic resolution left Enabled with its least and most "
            "the static share, which draws as off does); the rule is not switched off between readings, since the switch slowed the GPU for "
            "up to 30 s (the plan's PR 2).", ""] if parked_base else []),
         f"Each point stands for a cell of {step:g} m by {step:g} m ({step * step:g} sq m). A point's frame rate is its worst way of four. "
         "\"off\" is the rule off (the static share TSR draws), \"on\" the rule on (`rd.SquareDynRes 1`: the engine's controller between "
         "`rd.SquareDynResMin` and the static share, aiming under `rd.SquareDynResBudget`), \"s<n>\" the rule held everywhere with its least "
         "and most pinned to n % (`rd.SquareDynRes 2`, `rd.SquareDynResFix <n>`; a share over the static one is drawn at the static one). "
         + ("Each way is read on, parked and then at each fixed share, in that order at every way. " if parked_base else
          "Each way is read off, on, off and then at each fixed share, in that order at every way; its two \"off\" readings are averaged. ")
         + "The drawn share is read on the render thread (the main view's scene colour before depth of field against its output). "
         "\"rule held\" is the share of ways where the mode held through its reading; an \"on\" way where it did not is the rule at that "
         "place (past its band) and is kept; a fixed share that never took is left out.", ""]
    if info:
        L += ["## Runs", "", "| file | resolution | GPU | when | quality | screen % | groups |", "|---|---|---|---|---|---|---|"]
        for fn, p in info: L.append("| " + " | ".join([fn] + [x.replace("|", "/") for x in p[:6]]) + " |")
        L.append("")
    # ---- per city
    L += ["## By city", "", f"Points at {fmt(limit, 0)} fps or more, the area under {fmt(limit, 0)}, and the frame rates (a point's worst way).", ""]
    lim = fmt(limit, 0)
    hdr = (f"| city | hour | mode | points | at {lim}+ | area under {lim} (sq m) | mean fps | median | slowest | drawn mean | drawn least | "
           "GPU ms | rule held |")
    L += [hdr, "|" + "---|" * 13]
    gains_all = []
    unmet = collections.Counter()
    for c in sorted(ab):
        ways = ab[c]
        wm = {k: way_means(v, unmet) for k, v in ways.items()}
        modes = mode_order({m for v in wm.values() for m in v})
        per_pt = collections.defaultdict(lambda: collections.defaultdict(list))   # mode -> (x, y) -> [way readings]
        for (x, y, yaw), v in wm.items():
            for m, r in v.items(): per_pt[m][(x, y)].append(r)
        for m in modes:
            pp = per_pt[m]
            if not pp: continue
            worst = [min(r["fps"] for r in rs) for rs in pp.values()]
            under = sum(1 for f in worst if f < limit)
            dm = [r["dmean"] for rs in pp.values() for r in rs if r["dmean"] > 0]
            dl = [r["dmin"] for rs in pp.values() for r in rs if r["dmin"] > 0]
            gp = [r["gpu"] for rs in pp.values() for r in rs]
            mt = [r["met"] for rs in pp.values() for r in rs]
            L.append(f"| {c[0]} | {c[1]} | {m} | {len(worst)} | {100.0 * (len(worst) - under) / len(worst):.0f} % | {under * step * step:.0f} | "
                     f"{fmt(float(np.mean(worst)))} | {fmt(float(np.median(worst)))} | {fmt(min(worst))} | "
                     f"{fmt(float(np.mean(dm)) * 100 if dm else None, 0)} % | {fmt(min(dl) * 100 if dl else None, 0)} % | {fmt(float(np.mean(gp)))} | "
                     f"{100.0 * sum(mt) / len(mt):.0f} % |")
        for k, v in wm.items():
            if "on" in v and "off" in v:
                gains_all.append({"city": c[0], "hour": c[1], "x": k[0], "y": k[1], "yaw": k[2], "off": v["off"]["fps"], "on": v["on"]["fps"], "met": v["on"]["met"],
                                  "off_spread": v["off"]["spread"], "gpu_off": v["off"]["gpu"], "gpu_on": v["on"]["gpu"]})
    L.append("")
    if unmet:
        L += ["Fixed-share readings left out because the share never took: " + ", ".join(f"{m} {n}" for m, n in sorted(unmet.items())) + ".", ""]
    # ---- paired gains
    if gains_all:
        L += ["## The gain, way by way", "",
              ("Each way's \"on\" against its own parked reading (one reading: no spread of its own)." if parked_base else
               "Each way's \"on\" against its own \"off\" (the mean of its two). The spread of the two offs is the session's own noise at that way."), "",
              f"| city | hour | ways | rule held | mean gain fps | median | spread (sd) | ways faster | mean ratio | ways off under {lim} | "
              f"of them {lim}+ on | mean off spread | GPU ms off | GPU ms on |",
              "|" + "---|" * 14]
        by = collections.defaultdict(list)
        for g in gains_all: by[(g["city"], g["hour"])].append(g)
        for (city, hour), gs in sorted(by.items()):
            d = np.array([g["on"] - g["off"] for g in gs]); r = np.array([g["on"] / max(g["off"], 0.1) for g in gs])
            low = [g for g in gs if g["off"] < limit]
            L.append(f"| {city} | {hour} | {len(gs)} | {sum(g['met'] for g in gs)} | {fmt(float(d.mean()))} | {fmt(float(np.median(d)))} | {fmt(float(d.std()))} | "
                     f"{sum(1 for x in d if x > 0)} | {fmt(float(r.mean()), 2)} | {len(low)} | {sum(1 for g in low if g['on'] >= limit)} | "
                     f"{fmt(float(np.mean([g['off_spread'] for g in gs])))} | {fmt(float(np.mean([g['gpu_off'] for g in gs])))} | "
                     f"{fmt(float(np.mean([g['gpu_on'] for g in gs])))} |")
        L.append("")
    # ---- outside the band
    if dynout:
        L += ["## Outside the band", "", "After each city's points she is put on open ground 40 m beyond the band with `rd.SquareDynRes 1`.", "",
              "| city | hour | x m | y m | engine | drawn | the rule holds | parked |", "|---|---|---|---|---|---|---|---|"]
        for o in dynout:
            dr = f"{fmt(o['drawn'] * 100, 0)} %" if o["drawn"] >= 0 else "-"
            L.append(f"| {o['city']} | {o['hour']} | {o['x']:.0f} | {o['y']:.0f} | {o['status']} | {dr} | {o['holds'] if o['holds'] >= 0 else '-'} | {o['parked'] if o['parked'] >= 0 else '-'} |")
        L.append("")
    # ---- pictures
    if shots:
        rows = crops_for(shots, shot_dir, pic_dir)
        if rows:
            L += ["## How much softer", "",
                  "Pictures at the square's middle point, the HUD off, each mode after its settle; each strip is the same 360 px crop at 100 % "
                  "(the busiest part of the picture's middle among the parts that stayed the same in every mode: the square's people walk between "
                  "the pictures, so the whole picture's figure moves with them and the crop's is the one to read). Sharpness is the mean "
                  "gradient magnitude of the luminance (lower is softer), of the whole picture and of the crop, and its ratio to \"off\". "
                  "\"crop moved\" is how much the crop changed between the modes at 1/16 size (grey levels; under 4 is still).", "",
                  "| city | way | mode | drawn | sharpness, whole | to off | sharpness, crop | to off | crop moved |",
                  "|---|---|---|---|---|---|---|---|---|"]
            base = {(r["city"], r["hour"], r["yaw"]): r for r in rows if r["mode"] == "off"}
            for r in rows:
                b = base.get((r["city"], r["hour"], r["yaw"]))
                L.append(f"| {r['city']} {r['hour']} | {r['yaw']} | {r['mode']} | {fmt(r['drawn'] * 100, 0)} % | {fmt(r['sharp_all'], 2)} | "
                         f"{fmt(r['sharp_all'] / b['sharp_all'], 2) if b else '-'} | {fmt(r['sharp_crop'], 2)} | {fmt(r['sharp_crop'] / b['sharp_crop'], 2) if b else '-'} | {fmt(r.get('crop_moved'), 1)} |")
            L.append("")
            # (the summary: each mode's crops against off's where the crop stayed still (under 4 grey levels); "s50" draws what off draws,
            #  so its spread is what one crop's ratio moves by with nothing changed: a softening smaller than that is not shown)
            L += ["Each mode's crops against \"off\", the crops that stayed still only. \"s50\" draws the same share as \"off\": its "
                  "ratios' spread is the pictures' own noise, and a mode within it is not shown softer.", "",
                  "| mode | crops still | of | mean crop to off | least | most |", "|---|---|---|---|---|---|"]
            for m in mode_order({r["mode"] for r in rows if r["mode"] != "off"}):
                rs = [r for r in rows if r["mode"] == m]
                ok = [r["sharp_crop"] / base[(r["city"], r["hour"], r["yaw"])]["sharp_crop"] for r in rs
                      if (r["city"], r["hour"], r["yaw"]) in base and 0.0 <= r.get("crop_moved", -1) < 4.0]
                L.append(f"| {m} | {len(ok)} | {len(rs)} | {fmt(float(np.mean(ok)), 2) if ok else '-'} | "
                         f"{fmt(min(ok), 2) if ok else '-'} | {fmt(max(ok), 2) if ok else '-'} |")
            L.append("")
            rel = os.path.relpath(pic_dir, os.path.dirname(os.path.abspath(out_md))).replace("\\", "/")
            for name in sorted({r["picture"] for r in rows if "picture" in r}):
                L += [f"![{name}]({rel}/{name})", ""]
    open(out_md, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
    print(f"wrote {out_md}: {sum(len(v) for v in ab.values())} ways, {len(dynout)} outside readings, {len(shots)} pictures")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

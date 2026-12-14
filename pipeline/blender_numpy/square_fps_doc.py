"""Where each town square's frame rate falls under 30, how large that area is and how dense its NPCs are (the user's of 2026-12-13,
docs/square_fps_plan.md). Reads the lines RD/RDSquareFps.cpp writes (pipeline/square_fps.ps1 keeps them in
claude_ue5/SourceArt/perf16/squarefps_<label>.txt) and writes a markdown report and a heat map a city and hour.

    python square_fps_doc.py <out.md> <pictures dir> <file> [<file> ...] [--recheck <out file>] [--band 1] [--limit 30] [--drop <city>@<file>]

A later file's point at the same place (within 1.5 m) is the same point: each of its ways is the mean of the two readings, or the faster where they
are more than 5 fps apart (the GPU's slow spells and stalls are the machine's), and the pairs are reported. Give the first pass, then its recheck. --drop leaves a city's lines in one file out
(the six-city run's Kethrys Spire read 9 fps at the end of a 4-hour session and 26 in a fresh game). A point's frame rate is its
worst way of the four (the player turns); the mean of the four is given beside it. Each point stands for a cell of the step's side (6 m: 36 sq
m). Densities are NPCs a 100 sq m: round a point from its "near" line (10 m), and over a slow region from the NPC snapshots taken while its
points were measured (the NPCs inside the region's own cells over its area). --recheck writes the points within --band of 30, 25 or 20, the stalled and those under 20 measured once, for
square_fps.ps1 -Recheck. Needs numpy and Pillow."""
import sys, os, math, collections
import numpy as np
from PIL import Image, ImageDraw, ImageFont

KINDS = ("crowd", "shoppers", "passers", "children", "wanderers", "figures", "keepers", "workers", "townsfolk", "guards", "others")


def parse(files, drop=()):
    info = []; squares = {}; tiles = collections.defaultdict(list); counts = {}; jobs = {}; tile_src = {}
    pts = {}           # (city, hour) -> {(xr, yr): {"x","y","insq","ways":{yaw: row}, "near": {...}, "npc": [(x,y,k)], "src": file}}
    skips = collections.defaultdict(list)
    for fi, fn in enumerate(files):
        idx = {}       # (city, hour, i) -> key, this file's own point numbers
        for ln in open(fn, encoding="utf-8", errors="replace"):
            p = ln.rstrip("\n").split("|")
            if len(p) < 2 or p[0] != "sqmap": continue
            k = p[1]
            if len(p) > 2 and (p[2], fi) in drop and k in ("pt", "near", "npc", "skip", "square", "count", "jobdone", "jobskip", "tile"): continue
            if k == "info": info.append((os.path.basename(fn), p[2:]))
            elif k == "square": squares[(p[2], p[3])] = tuple(float(v) for v in p[4:9])
            elif k == "tile" and tile_src.setdefault((p[2], p[3]), fi) == fi:          # (a city's tiles from the first file that has them)
                tiles[(p[2], p[3])].append((float(p[4]), float(p[5]), int(p[6]), int(p[7])))
            elif k == "count": counts[(p[2], p[3])] = p[4:]
            elif k in ("jobdone", "jobskip"):
                if not (k == "jobskip" and jobs.get((p[2], p[3]), ("",))[0] == "jobdone"): jobs[(p[2], p[3])] = (k, p[4] if len(p) > 4 else "")
            elif k == "skip": skips[(p[2], p[3])].append((float(p[4]), float(p[5]), p[6] if len(p) > 6 else ""))
            elif k == "pt" and len(p) >= 20:
                c = (p[2], p[3]); x, y = float(p[5]), float(p[6])
                d = pts.setdefault(c, {})
                key = next((kk for kk, v in d.items() if abs(v["x"] - x) <= 1.5 and abs(v["y"] - y) <= 1.5), (round(x, 1), round(y, 1)))
                if idx.get((c, p[4])) != key:
                    idx[(c, p[4])] = key
                    old = d.get(key)
                    if old is None: d[key] = {"x": x, "y": y, "insq": int(p[18]), "ways": {}, "near": None, "npc": [], "src": fi, "pairs": []}
                    elif old["src"] != fi: old["src"] = fi; old["npc"] = []; old["again"] = True
                row = {"fps": float(p[8]), "p95": float(p[9]), "game": float(p[10]), "draw": float(p[11]), "gpu": float(p[12]),
                       "frames": int(p[13]), "n10": float(p[14]), "n20": float(p[15]), "screen": float(p[16]), "drawn": float(p[17]),
                       "moved": float(p[19]), "src": fi}
                # (a way measured in two games: the mean of the two when they agree within 5 fps (the faster alone would favour the points
                #  measured twice by about 1 fps); the faster when they do not: the GPU's slow spells (2 to 3 times its time for seconds,
                #  the same place 25 fps or more in the other game) and its stalls are the machine's, not the place's. Pairs kept for the report)
                w0 = d[key]["ways"].get(int(p[7]))
                if w0 is not None and w0["src"] != fi:
                    d[key]["pairs"].append((w0["fps"], row["fps"], w0["frames"], row["frames"]))
                    if min(w0["frames"], row["frames"]) >= 60 and abs(w0["fps"] - row["fps"]) <= 5:
                        row = dict(row, **{f: (w0[f] + row[f]) / 2 for f in ("fps", "p95", "game", "draw", "gpu", "n10", "n20", "screen", "drawn")})
                    elif w0["fps"] >= row["fps"]: continue
                d[key]["ways"][int(p[7])] = row
            elif k == "near" and len(p) >= 19:
                key = idx.get(((p[2], p[3]), p[4]))
                if key: pts[(p[2], p[3])][key]["near"] = {"total": int(p[5]), "kinds": [int(v) for v in p[6:17]], "per100": float(p[19]) if len(p) > 19 else None}
            elif k == "npc" and len(p) >= 8:
                key = idx.get(((p[2], p[3]), p[4]))
                if key: pts[(p[2], p[3])][key]["npc"].append((float(p[5]), float(p[6]), int(p[7])))
    return info, squares, tiles, counts, jobs, pts, skips


def regions(P, step):
    """the points joined into regions: neighbours within 1.5 steps (the diagonal too: a point moved onto a neighbouring tile, or a
    skipped one between, broke a 4-connected join into single points)"""
    keys = list(P); seen = set(); out = []
    for k in keys:
        if k in seen: continue
        st = [k]; seen.add(k); comp = []
        while st:
            a = st.pop(); comp.append(a)
            for b in keys:
                if b in seen: continue
                dx, dy = abs(P[a]["x"] - P[b]["x"]), abs(P[a]["y"] - P[b]["y"])
                if dx * dx + dy * dy <= (1.5 * step) ** 2:
                    seen.add(b); st.append(b)
        out.append(comp)
    return sorted(out, key=len, reverse=True)


def r2(xs, ys):
    xs, ys = np.asarray(xs, float), np.asarray(ys, float)
    if len(xs) < 3 or xs.std() == 0 or ys.std() == 0: return float("nan")
    return float(np.corrcoef(xs, ys)[0, 1] ** 2)


def fmt(v, d=2):
    return "-" if v != v else f"{v:.{d}f}"


def fps_colour(f, limit):
    # (under 20 dark red, 20-25 red, 25-limit orange, limit-limit+5 yellow, over it green)
    if f < 20: return (120, 0, 0)
    if f < 25: return (210, 30, 30)
    if f < limit: return (240, 140, 30)
    if f < limit + 5: return (230, 210, 60)
    return (60, 170, 70)


def heat_map(path, city, hour, sq, tl, P, skips, step, limit, rgs_slow):
    xs = [t[0] for t in tl] + [v["x"] for v in P.values()]; ys = [t[1] for t in tl] + [v["y"] for v in P.values()]
    if not xs: return False
    x0, x1, y0, y1 = min(xs) - step, max(xs) + step, min(ys) - step, max(ys) + step
    S = 10.0  # pixels a metre
    W, H = int((x1 - x0) * S) + 1, int((y1 - y0) * S) + 60
    im = Image.new("RGB", (W, H), (25, 25, 28)); d = ImageDraw.Draw(im)
    def px(x, y): return ((x - x0) * S, (y - y0) * S + 60)   # (x east, y down the picture: the game's +Y)
    ts = sq[4] if sq else 3.0
    for (x, y, k, insq) in tl:
        a, b = px(x - ts / 2, y - ts / 2), px(x + ts / 2, y + ts / 2)
        d.rectangle([a, b], fill={0: (70, 70, 74), 1: (45, 45, 50), 2: (35, 35, 38), 3: (20, 20, 22)}.get(k, (40, 40, 40)))
    for v in P.values():
        f = min(w["fps"] for w in v["ways"].values())
        a, b = px(v["x"] - step / 2, v["y"] - step / 2), px(v["x"] + step / 2, v["y"] + step / 2)
        d.rectangle([a, b], fill=fps_colour(f, limit), outline=(20, 20, 20))
        d.text((a[0] + 3, a[1] + 3), f"{f:.1f}", fill=(0, 0, 0))
    for (x, y, why) in skips:
        a = px(x, y); d.line([a[0] - 4, a[1] - 4, a[0] + 4, a[1] + 4], fill=(150, 150, 150)); d.line([a[0] - 4, a[1] + 4, a[0] + 4, a[1] - 4], fill=(150, 150, 150))
    if sq:
        d.rectangle([px(sq[0], sq[1]), px(sq[2], sq[3])], outline=(255, 255, 255), width=2)
    for i, comp in enumerate(rgs_slow[:9]):
        cx = np.mean([P[k]["x"] for k in comp]); cy = np.mean([P[k]["y"] for k in comp])
        a = px(cx, cy); d.text((a[0] - 4, a[1] - 18), f"R{i + 1}", fill=(255, 255, 255))
    d.rectangle([0, 0, W, 58], fill=(15, 15, 18))
    d.text((8, 6), f"{city} {int(float(hour)):02d}:00  worst way of four, frames a second  (white: the square; grey: tiles; x: no room to stand)", fill=(230, 230, 230))
    lx = 8
    for lab, f in (("<20", 10), ("20-25", 22), (f"25-{limit:.0f}", limit - 1), (f"{limit:.0f}-{limit + 5:.0f}", limit + 1), (f">{limit + 5:.0f}", limit + 9)):
        d.rectangle([lx, 30, lx + 16, 46], fill=fps_colour(f, limit)); d.text((lx + 20, 32), lab, fill=(230, 230, 230)); lx += 90
    im.save(path)
    return True


def main(argv):
    out_md, pic_dir = argv[0], argv[1]
    rest = argv[2:]; files = []; recheck = None; band = 1.0; limit = 30.0; drops = []
    i = 0
    while i < len(rest):
        a = rest[i]
        if a == "--recheck": recheck = rest[i + 1]; i += 2
        elif a == "--band": band = float(rest[i + 1]); i += 2
        elif a == "--limit": limit = float(rest[i + 1]); i += 2
        elif a == "--drop": drops.append(rest[i + 1]); i += 2
        else: files.append(a); i += 1
    drop = set()
    for d in drops:   # "<city>@<file>": that city's lines in that file left out (a run whose readings were a fault of the session)
        dc, df = d.rsplit("@", 1)
        hit = [fi for fi, fn in enumerate(files) if os.path.normcase(os.path.abspath(fn)) == os.path.normcase(os.path.abspath(df))]
        assert hit, f"--drop {d}: no such file among the inputs"
        drop.update((dc, fi) for fi in hit)
    info, squares, tiles, counts, jobs, pts, skips = parse(files, drop)
    os.makedirs(pic_dir, exist_ok=True)
    step = 6.0; minf = 60
    for _, f in info:
        s = " ".join(f)
        if "step " in s:
            try: step = float(s.split("step ")[1].split()[0])
            except Exception: pass
        if "frames " in s:
            try: minf = int(s.split("frames ")[1].split()[0])
            except Exception: pass
    cell = step * step
    L = [f"# Town squares under {limit:.0f} frames a second", "",
         "Written by `pipeline/blender_numpy/square_fps_doc.py` from the lines of `RD/RDSquareFps.cpp` (`pipeline/square_fps.ps1`); the plan is "
         "`docs/square_fps_plan.md`.", "",
         f"Each point was measured four ways (north, east, south, west); its frame rate here is its **worst way** (the mean of the four beside "
         f"it). A point stands for a cell {step:.0f} m a side ({cell:.0f} sq m). A density is NPCs a 100 sq m.", ""]
    L += ["## Runs", "", "| file | screen | GPU | when | quality | screen % | groups | settings |", "|---|---|---|---|---|---|---|---|"]
    for fn, f in info:
        L.append("| " + " | ".join([fn] + (f + [""] * 7)[:7]) + " |")
    L.append("")
    summary = ["## Every city", "",
               f"| city | hour | points | in the square | under {limit:.0f} (worst way) | area under {limit:.0f} | share of the square | under 25 | under 20 | "
               f"slowest | median | NPCs a 100 sq m, slow / rest (10 m) | in the slow regions | NPCs on screen, slow / rest | limited by |",
               "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
    detail = []; rc = []; facts = []
    for c in sorted(pts, key=lambda c: (c[0], float(c[1]))):
        city, hour = c
        # (a way that did not reach its frames within the measure's cap was a stall (a GPU hang of seconds a frame: Graymourne's points 68
        # and 69 read 0.3 fps for 40 s, then their next ways 20), not the place's rate: left out of the point and listed, and measured again)
        stalls = []
        for k, v in pts[c].items():
            for y in [y for y, w in v["ways"].items() if w["frames"] < minf]:
                stalls.append((k, v["x"], v["y"], y, v["ways"][y]["fps"], v["ways"][y]["frames"])); v.setdefault("stalled", {})[y] = v["ways"].pop(y)
        P = {k: v for k, v in pts[c].items() if v["ways"]}
        if not P: continue
        worst = {k: min(w["fps"] for w in v["ways"].values()) for k, v in P.items()}
        mean = {k: float(np.mean([w["fps"] for w in v["ways"].values()])) for k, v in P.items()}
        slow = [k for k in P if worst[k] < limit]; fast = [k for k in P if worst[k] >= limit]
        insq = [k for k in P if P[k]["insq"]]; slow_in = [k for k in slow if P[k]["insq"]]
        u25 = [k for k in P if worst[k] < 25]; u20 = [k for k in P if worst[k] < 20]
        def dens(ks):
            v = [P[k]["near"]["total"] / (math.pi * 100.0) * 100.0 for k in ks if P[k]["near"]]
            return float(np.mean(v)) if v else float("nan")
        def onscr(ks):
            v = [np.mean([w["screen"] for w in P[k]["ways"].values()]) for k in ks]
            return float(np.mean(v)) if v else float("nan")
        # (the limit of each slow way: its frame's longest part of the three)
        lim = collections.Counter()
        for k in slow:
            for w in P[k]["ways"].values():
                if w["fps"] < limit: lim[max((("GPU", w["gpu"]), ("game", w["game"]), ("draw", w["draw"])), key=lambda t: t[1])[0]] += 1
        # (the NPCs in a region's own cells, from the snapshots taken while its points were measured)
        def in_cells(comp, x, y):
            return any(abs(x - P[k]["x"]) <= step / 2 and abs(y - P[k]["y"]) <= step / 2 for k in comp)
        ex = (min(v["x"] for v in P.values()), max(v["x"] for v in P.values()), min(v["y"] for v in P.values()), max(v["y"] for v in P.values()))
        def at_edge(comp):
            # (a region on the mapped band's outer edge goes on past it: the map does not say where it ends)
            return any(abs(P[k]["x"] - ex[0]) < step / 2 or abs(P[k]["x"] - ex[1]) < step / 2 or abs(P[k]["y"] - ex[2]) < step / 2 or abs(P[k]["y"] - ex[3]) < step / 2 for k in comp)
        def region_rows(th):
            rgs_ = regions({k: P[k] for k in P if worst[k] < th}, step); rows = []
            for ri, comp in enumerate(rgs_):
                area = len(comp) * cell
                snaps = [P[k]["npc"] for k in comp if P[k]["npc"]]
                n_in = [sum(1 for (x, y, kk) in s if in_cells(comp, x, y)) for s in snaps]
                kinds = collections.Counter(KINDS[kk] if 0 <= kk < len(KINDS) else str(kk) for s in snaps for (x, y, kk) in s if in_cells(comp, x, y))
                dn = (float(np.mean(n_in)) / area * 100.0) if n_in else float("nan")
                fs = [worst[k] for k in comp]
                cx = float(np.mean([P[k]["x"] for k in comp])); cy = float(np.mean([P[k]["y"] for k in comp]))
                sq = squares.get(c)
                off = f"{cx - (sq[0] + sq[2]) / 2:+.0f}, {cy - (sq[1] + sq[3]) / 2:+.0f}" if sq else "?"
                nk = len(snaps) or 1
                rows.append((ri + 1, len(comp), area, min(fs), float(np.mean(fs)), float(np.mean(n_in)) if n_in else float("nan"), dn, off,
                             ", ".join(f"{k} {v / nk:.1f}" for k, v in kinds.most_common(5)), at_edge(comp)))
            return rgs_, rows
        rgs, rg_rows = region_rows(limit)
        slow_area = sum(r[2] for r in rg_rows)
        rg_den = (sum(r[5] for r in rg_rows if r[5] == r[5]) / slow_area * 100.0) if slow_area else float("nan")
        fsv = sorted(worst.values())
        summary.append(f"| {city} | {int(float(hour)):02d}:00 | {len(P)} | {len(insq)} | {len(slow)} | {len(slow) * cell:.0f} sq m | "
                       f"{(100.0 * len(slow_in) / len(insq)) if insq else 0:.0f} % | {len(u25) * cell:.0f} sq m | {len(u20) * cell:.0f} sq m | {fsv[0]:.1f} | "
                       f"{fsv[len(fsv) // 2]:.1f} | {fmt(dens(slow))} / {fmt(dens(fast))} | {fmt(rg_den)} | {fmt(onscr(slow), 0)} / {fmt(onscr(fast), 0)} | "
                       + (", ".join(f"{k} {v}" for k, v in lim.most_common()) or "-") + " |")
        # (what goes with the frame rate, over every way of every point)
        W = [w for v in P.values() for w in v["ways"].values()]
        fr = [w["fps"] for w in W]
        cor = {k: r2([w[k] for w in W], fr) for k in ("n10", "n20", "screen", "drawn", "gpu", "game", "draw")}
        facts.append({"city": city, "n": len(P), "slow": len(slow), "u25": len(u25), "u20": len(u20), "cor": cor, "median": fsv[len(fsv) // 2],
                      "d25": dens(u25), "d25r": dens([k for k in P if worst[k] >= 25]), "dall": dens(list(P))})
        pic = os.path.join(pic_dir, f"squarefps_{city.replace(' ', '')}_{int(float(hour)):02d}.png")
        heat_map(pic, city, hour, squares.get(c), tiles.get(c, []), P, skips.get(c, []), step, limit, rgs)
        cn = counts.get(c)
        detail += [f"## {city} at {int(float(hour)):02d}:00", "",
                   f"![{city}]({os.path.relpath(pic, os.path.dirname(os.path.abspath(out_md))).replace(os.sep, '/')})", "",
                   f"- {len(P)} points ({len(insq)} in the square, the rest in the {step * 2:.0f} m round it), {len(skips.get(c, []))} places with no room to stand.",
                   f"- The square's people when its map began (`rd.SquareCount`): {cn[1] if len(cn) > 1 else '?'}." if cn else "- No square count.",
                   f"- Under {limit:.0f}: {len(slow)} points, {len(slow) * cell:.0f} sq m ({(100.0 * len(slow_in) / len(insq)) if insq else 0:.0f} % of the square's points); "
                   f"by the mean of the four ways {sum(1 for k in P if mean[k] < limit)} points.",
                   f"- Frame rate against (r squared, every way of every point): NPCs within 10 m {cor['n10']:.2f}, within 20 m {cor['n20']:.2f}, "
                   f"on screen {cor['screen']:.2f}, drawn {cor['drawn']:.2f}; the GPU's ms {cor['gpu']:.2f}, the game thread's {cor['game']:.2f}, "
                   f"the draw thread's {cor['draw']:.2f}.", ""]
        pairs = [pr for v in pts[c].values() for pr in v.get("pairs", []) if min(pr[2], pr[3]) >= minf]
        if pairs:
            dif = [b - a for a, b, _, _ in pairs]
            far = [pr for pr in pairs if abs(pr[1] - pr[0]) > 5]
            detail[-1:] = [f"- Measured in two games: {sum(1 for v in pts[c].values() if v.get('pairs'))} points ({len(pairs)} ways); the second game's reading against "
                           f"the first's {float(np.mean(dif)):+.1f} fps on average, {float(np.std(dif)):.1f} apart typically (standard deviation); {len(far)} ways "
                           f"more than 5 fps apart (the GPU's slow spells), the faster kept; the others the mean of the two"
                           + (": " + "; ".join(f"{a:.1f} / {b:.1f}" for a, b, _, _ in far[:8]) + (" ..." if len(far) > 8 else "") if far else "") + ".", ""]
        if stalls:
            detail[-1:] = [f"- Stalls left out ({len(stalls)} ways under {minf} frames in the measure's time, the GPU seconds a frame): "
                           + "; ".join(f"at ({float(s[1]):.1f}, {float(s[2]):.1f}) m facing {s[3]}: {s[4]:.1f} fps, {s[5]} frames" for s in stalls) + ".", ""]
        # (by threshold: at 4K with TSR the whole town can be under 30, and the steps under it say where it is worst)
        detail += ["| under | points | area | share of the square's points | NPCs a 100 sq m round them (10 m) | the rest's | in its regions |", "|---|---|---|---|---|---|---|"]
        ths = [limit] + [t for t in (25.0, 20.0) if t < limit]
        for th in ths:
            ks = [k for k in P if worst[k] < th]; rest = [k for k in P if worst[k] >= th]
            _, rr = region_rows(th); ar = sum(r[2] for r in rr)
            dr = (sum(r[5] for r in rr if r[5] == r[5]) / ar * 100.0) if ar else float("nan")
            detail.append(f"| {th:.0f} | {len(ks)} | {len(ks) * cell:.0f} sq m | {(100.0 * sum(1 for k in ks if P[k]['insq']) / len(insq)) if insq else 0:.0f} % | "
                          f"{fmt(dens(ks))} | {fmt(dens(rest))} | {fmt(dr)} |")
        detail.append("")
        for th in ths:
            _, rr = region_rows(th)
            if not rr: continue
            detail += [f"Regions under {th:.0f} (R numbers on the picture are those under {limit:.0f}; \"on the edge\": the region reaches the mapped band's outer edge and goes on past it):", "",
                       f"| region | points | area | slowest | mean | NPCs in it | a 100 sq m | its middle from the square's (m, x y) | most of its NPCs (a snapshot) | on the edge |",
                       "|---|---|---|---|---|---|---|---|---|---|"]
            detail += [f"| R{r[0]} | {r[1]} | {r[2]:.0f} sq m | {r[3]:.1f} | {r[4]:.1f} | {r[5]:.1f} | {r[6]:.2f} | {r[7]} | {r[8]} | {'yes' if r[9] else ''} |" for r in rr[:10]]
            if len(rr) > 10: detail.append(f"| ... {len(rr) - 10} more of 1 to {max(r[1] for r in rr[10:])} points | | | | | | | | | |")
            detail.append("")
        # (measured again: a point within --band of any threshold (30, 25, 20: at 4K with TSR every point is under 30), a point with a
        # stalled way, and a point under 20 measured once: a slow spell lies on points measured one after another, a strip of the map
        # (Ashenreach's 14 under 20 were its points 23 to 38))
        for k, v in pts[c].items():
            w = worst.get(k)
            if v.get("stalled") or (w is not None and ((w < 20 and not v.get("pairs")) or any(abs(w - th) <= band for th in (limit, 25.0, 20.0)))):
                rc.append(f"{city}|{hour}|{v['x']:.2f}|{v['y']:.2f}")
    for c, (k, why) in sorted(jobs.items()):
        if k == "jobskip": summary.append(f"| {c[0]} | {c[1]} | skipped: {why} |" + " |" * 12)
    F = []
    if facts:
        def rng(key, sub=None, d=2):
            v = [f[key][sub] if sub else f[key] for f in facts]; v = [x for x in v if x == x]
            return f"{min(v):.{d}f} to {max(v):.{d}f}" if v else "-"
        n = sum(f["n"] for f in facts)
        F = ["## What the numbers say", "",
             f"- **Under {limit:.0f} nearly everywhere**: {sum(f['slow'] for f in facts)} of the {n} points of the {len(facts)} cities' squares and the band round "
             f"them are under {limit:.0f} frames a second (their slowest way); a city's median point {rng('median', d=1)}. Under 25: "
             + ", ".join(f"{f['city']} {f['u25'] * cell:.0f} sq m" for f in facts) + "; under 20: "
             + ", ".join(f"{f['city']} {f['u20'] * cell:.0f} sq m" for f in facts) + ".",
             f"- **The GPU sets the rate, not the people near**: over every way of every point, r squared with the GPU's time {rng('cor', 'gpu')} by city; "
             f"with the NPCs within 10 m {rng('cor', 'n10')}, within 20 m {rng('cor', 'n20')}, on screen {rng('cor', 'screen')}, drawn {rng('cor', 'drawn')}.",
             "- **NPCs a 100 sq m within 10 m**, where a point is under 25 against where it is not: "
             + ", ".join(f"{f['city']} {fmt(f['d25'])} / {fmt(f['d25r'])}" for f in facts)
             + f"; over the whole map {rng('dall')}. Denser where it is slow in {sum(1 for f in facts if f['d25'] == f['d25'] and f['d25r'] == f['d25r'] and f['d25'] > 1.2 * f['d25r'])} "
             f"of {len(facts)} cities (by a fifth or more); the NPCs within 20 m explain at most {100 * max(f['cor']['n20'] for f in facts):.0f} % of the frame rate's "
             f"spread in any city. The NPCs drawn in the view explain up to {100 * max(f['cor']['drawn'] for f in facts):.0f} %, but a view into the square "
             "also takes in its stands and buildings: hidden, the crowd was worth 13 % at Brokenspire's square (27.5 to 31.2 fps in a "
             "Development game with DLSS Ultra Performance, `docs/performance.md`'s list 25 profile; the townsfolk and workers 11 %).", "",
             "## How it was measured", "",
             f"- Each point: she stands there, settles {1:.0f} s, then each way (north, east, south, west) is measured for 2.5 s and {minf} frames "
             "at least (8 s at most: a way short of its frames then is a stall); its frame rate is frames over time. The square's people were counted when its map began.",
             "- **A long game slows the GPU**: the first run's fifth city, Kethrys Spire, read 9 fps four hours in against 26 in a fresh game, the GPU "
             "99 % busy at 98 W against 159 W. A game maps three cities at most, and that city's lines were left out (`--drop`).",
             "- **The GPU's slow spells**: from a few seconds at 2 to 3 times its usual time to minutes at a third more (Brokenspire's recheck: "
             "its GPU's median 42 to 45 ms over a third of the run, 33 to 36 before and after; its first map 33 to 36 throughout), at any place "
             "(the same place 25 fps or more in another game; the fast reading is the one another game repeats, and the one `-RDPerf` reads). "
             "The points near a threshold, under 15 or stalled were measured again in another game; two readings within 5 fps are averaged, "
             "two further apart give the faster. Each city's section says how far apart its two games were; a reading is good to about 2 fps.",
             "- **Brokenspire's town is drawn anew each game**; a map's run takes the measuring runs' seed (16016, `-RDPerf`'s), so Brokenspire here "
             "is the town of `docs/performance.md`. The wild cities' plans are the same every game (their tiles alike line for line).", ""]
    with open(out_md, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(L + summary + [""] + F + detail) + "\n")
    print(f"wrote {out_md}: {len(pts)} city-hours, pictures in {pic_dir}")
    if recheck:
        with open(recheck, "w", encoding="utf-8", newline="\n") as fh: fh.write("\n".join(rc) + ("\n" if rc else ""))
        print(f"recheck: {len(rc)} points within {band} of {limit} into {recheck}")


if __name__ == "__main__":
    main(sys.argv[1:])

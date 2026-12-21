"""The blunt weapons' profiles (the list of 2026-12-19, docs/improvements30.txt; its plan docs/improvements30_plan.md, PR 9): which end of a
blunt weapon is its head, read from the profile along its long axis as 854 reads a sword's grip. 979's blunt frame took the head as the end
wider over its last 10 cm: the Troll's Maul's haft ends in a broad pommel and its head is round, so she held it by the head (43 cm across
at her palm in the audit). Here the mesh is cut in 1 cm slices along its principal axis; a slice with no vertex is unknown, not narrow (a
haft's long faces run through it); the handle is the longest run of slices under HANDLE_CM (7.5 cm, 792's rule) across, unknown ones
included; the head is the end on the run's other side (the longer stretch beyond the run); the grip `share` of the length up from the
butt, put inside the run (GRIP_IN cm from either of its ends) when the share falls outside it; its width there must be under HANDLE_CM, or
the weapon is refused (the caller raises). A mesh the rule cannot read takes an override ({"head": "+z"}: the head toward +z in the mesh's
own axes, Unreal's).
Pure Python (no numpy) so 979 runs it in the editor on its own vertices: profile(P, c, axes, share, head=None), P in cm.
Offline (numpy), on the hero viewer's export (its weapons/*.glb, glTF metres; written back in Unreal's axes and cm):
  python blunt_profile30.py <export dir> claude_ue5/SourceArt/list30/blunt_profile30.json [--blunt claude_ue5/SourceArt/list29/blunt29.json]
writes each blunt mesh's profile, the head 979's old rule took, the grip's width there and here, and the stand-in each class's clips take
(blunt29_clips.py's HEAD: cm from the palm to the head's middle, cm of haft behind the palm)."""
import json, math, os, sys

HANDLE_CM = 7.5        # (792's rule: a handle is under 7.5 cm across)
SLICE_CM = 1.0
RUN_SHARE = 0.30       # (the haft's run is at least this share of the weapon's length)
GRIP_IN = 4.0         # (cm the hand's middle keeps inside the handle's run from its ends: half a fist)
AXES = {"+x": (1, 0, 0), "-x": (-1, 0, 0), "+y": (0, 1, 0), "-y": (0, -1, 0), "+z": (0, 0, 1), "-z": (0, 0, -1)}


def _dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def _sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def axis_name(v):
    """the mesh axis nearest a way ("+z")"""
    k = max(range(3), key=lambda i: abs(v[i]))
    return ("+" if v[k] >= 0 else "-") + "xyz"[k]


def width_at(width, g, r0=0, r1=None):
    """the width at g cm from t0: the widest measured slice within 2 cm, or (a haft's long faces) the nearest measured slice on each side
    within the run r0..r1, the wider"""
    near = [w for i, w in enumerate(width) if w is not None and abs((i + 0.5) * SLICE_CM - g) <= 2.0]
    if near: return round(max(near), 1)
    r1 = len(width) - 1 if r1 is None else r1
    i0 = int(g / SLICE_CM)
    below = next((width[i] for i in range(min(i0, r1), r0 - 1, -1) if width[i] is not None), None)
    above = next((width[i] for i in range(max(i0, r0), r1 + 1) if width[i] is not None), None)
    got = [w for w in (below, above) if w is not None]
    return round(max(got), 1) if got else None


def profile(P, c, axes, share, head=None):
    """P: the mesh's vertices (cm, its own axes); c its middle; axes (a, b, z): the principal axis and two across it; share: where the hand
    closes from the butt (blunt29.json's grip_share); head: an override ("+z"). Returns a dict: the slices' widths, the handle's run, the
    head's way (the axis toward the head, +a or -a), the grip's place along a and its width there, and why if the rule could not read it"""
    a, b, z = axes
    t = [_dot(_sub(q, c), a) for q in P]
    t0, t1 = min(t), max(t); L = t1 - t0
    n = int(math.ceil(L / SLICE_CM)) + 1
    lo_b = [1e9] * n; hi_b = [-1e9] * n; lo_z = [1e9] * n; hi_z = [-1e9] * n; cnt = [0] * n
    for q, tt in zip(P, t):
        i = min(n - 1, int((tt - t0) / SLICE_CM)); d = _sub(q, c)
        vb, vz = _dot(d, b), _dot(d, z)
        if vb < lo_b[i]: lo_b[i] = vb
        if vb > hi_b[i]: hi_b[i] = vb
        if vz < lo_z[i]: lo_z[i] = vz
        if vz > hi_z[i]: hi_z[i] = vz
        cnt[i] += 1
    # (a slice of one or two vertices tells no width: unknown)
    width = [max(hi_b[i] - lo_b[i], hi_z[i] - lo_z[i]) if cnt[i] >= 3 else None for i in range(n)]
    # (the runs under a width, unknown slices carried; a run must start and end on a measured slice)
    def runs_under(lim):
        runs = []; s = None; last = None
        for i, w in enumerate(width):
            if w is None: continue
            if w < lim:
                if s is None: s = i
                last = i
            else:
                if s is not None: runs.append((s, last)); s = None
        if s is not None: runs.append((s, last))
        return runs
    out = {"length_cm": round(L, 1), "slices": [None if w is None else round(w, 1) for w in width]}
    # (the haft's run under 7.5 cm; a thicker haft (the Troll's Maul's, 10 to 13 cm) is found at the least width that gives a run of
    # RUN_SHARE of the length, and the weapon is then refused by its width at the hand unless an override allows it)
    lim = HANDLE_CM
    while True:
        runs = runs_under(lim)
        best = max(runs, key=lambda r: r[1] - r[0]) if runs else None
        if best and (best[1] + 1 - best[0]) * SLICE_CM >= RUN_SHARE * L: break
        lim += 2.5
        if lim > 30.0: break
    out["run_under_cm"] = lim
    if not best:
        out["why"] = "no slice under %.1f cm" % lim; return out
    r0, r1 = best
    lo_cm, hi_cm = r0 * SLICE_CM, (r1 + 1) * SLICE_CM          # (the run, cm from t0)
    beyond_lo, beyond_hi = lo_cm, L - hi_cm
    out["handle_cm"] = [round(lo_cm, 1), round(hi_cm, 1)]; out["beyond_cm"] = [round(beyond_lo, 1), round(beyond_hi, 1)]
    if head:
        v = AXES[head]; head_hi = _dot(v, a) >= 0; out["head_from"] = "override " + head
    elif abs(beyond_hi - beyond_lo) < 3.0:
        out["why"] = "the handle's run reaches both ends alike (%.1f and %.1f cm beyond it): no head by the profile" % (beyond_lo, beyond_hi)
        return out
    else:
        head_hi = beyond_hi > beyond_lo; out["head_from"] = "profile"
    # (the grip: share of the length from the butt, inside the run)
    g = (share * L) if head_hi else (L - share * L)
    g_in = min(max(g, lo_cm + GRIP_IN), hi_cm - GRIP_IN) if hi_cm - lo_cm > 2 * GRIP_IN else 0.5 * (lo_cm + hi_cm)
    out["grip_moved_cm"] = round(g_in - g, 1)
    out["grip_width_cm"] = width_at(width, g_in, r0, r1)
    out["head_hi"] = head_hi
    out["grip_t"] = t0 + g_in                                   # (along a, from c)
    out["grip_from_butt"] = round((g_in if head_hi else L - g_in) / L, 3)
    # (the stand-in's numbers: the head's middle from the grip, the haft behind it)
    head_len = beyond_hi if head_hi else beyond_lo
    head_mid = (L - head_len * 0.5) if head_hi else head_len * 0.5
    out["head_from_grip_cm"] = round(abs(head_mid - g_in), 1)
    out["butt_behind_grip_cm"] = round(g_in if head_hi else L - g_in, 1)
    out["head_len_cm"] = round(head_len, 1)
    return out


def old_rule(P, c, a, b, z):
    """979's blunt frame before (the end wider over its last 10 cm): True when the head is toward +a"""
    t = [_dot(_sub(q, c), a) for q in P]; t0, t1 = min(t), max(t)
    def width(lo, hi):
        Q = [_sub(q, c) for q, tt in zip(P, t) if lo <= tt <= hi]
        if len(Q) < 2: return 0.0
        return max(max(_dot(q, b) for q in Q) - min(_dot(q, b) for q in Q), max(_dot(q, z) for q in Q) - min(_dot(q, z) for q in Q))
    return width(t1 - 10.0, t1) >= width(t0, t0 + 10.0)


# ---------------------------------------------------------------- offline, on the viewer's export
def main():
    import numpy as np
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import anim30_measure as M
    args = sys.argv[1:]
    export, out_p = args[0], args[1]
    here = os.path.dirname(os.path.abspath(__file__)); root = os.path.normpath(os.path.join(here, "..", ".."))
    bj = os.path.join(root, "claude_ue5", "SourceArt", "list29", "blunt29.json")
    if "--blunt" in args: bj = args[args.index("--blunt") + 1]
    B = json.load(open(bj, encoding="utf-8"))
    rows = json.load(open(os.path.join(root, "claude_ue5", "SourceArt", "random_dungeon_magic5", "weapons_table.json"), encoding="utf-8"))
    rows = rows["weapons"] if isinstance(rows, dict) else rows
    prev = json.load(open(out_p, encoding="utf-8")) if os.path.exists(out_p) else {}
    overrides = prev.get("overrides", {})
    # (the blunt meshes and their types, from the heroes' weapons in the export)
    types = {}
    for h in sorted(os.listdir(export)):
        wp = os.path.join(export, h, "weapons.json")
        if not os.path.exists(wp): continue
        for w in json.load(open(wp, encoding="utf-8"))["weapons"]:
            if not w.get("mesh") or not (str(w.get("damage_type", "")).lower() == "blunt" or any("B29" in x for x in w.get("attacks") or [])):
                continue
            nm = w["name"]
            for pre in ("Fine ", "Masterwork ", "Exalted ", "Divine ", "Celestial "):
                if nm.startswith(pre): nm = nm[len(pre):]
            row = next((r for r in rows if r.get("name") == nm), None)
            ty = (row or {}).get("type") or w.get("type") or "?"
            types.setdefault(w["mesh"], {"names": set(), "type": ty, "heroes": set()})
            types[w["mesh"]]["names"].add(nm); types[w["mesh"]]["heroes"].add(h)
    res = {}
    for mesh, info in sorted(types.items()):
        f = os.path.join(export, "weapons", mesh + ".glb")
        if not os.path.exists(f): res[mesh] = {"why": "no " + f}; continue
        G = M.weapon_points(f)
        # (glTF metres -> Unreal's axes, cm: UE (x, y, z) = glTF (x, z, y) x 100)
        P = np.c_[G[:, 0], G[:, 2], G[:, 1]] * 100.0
        c = P.mean(0); V = np.linalg.svd(P - c, full_matrices=False)[2]
        a, b = V[0], V[1]; zz = np.cross(a, b)
        Pl = [tuple(map(float, q)) for q in P]
        ty = info["type"]; ov = overrides.get(mesh, {})
        if ty == "flail":
            # (a flail's haft is a plain rod: its head hangs from the chain at its tip, flail29.json's own frame: +z, the grip at its
            # 'grip'; measured here only for its width at the hand)
            FJ = json.load(open(os.path.join(root, "claude_ue5", "SourceArt", "list29", "flail29.json"), encoding="utf-8"))["designs"]
            d = next(v for v in FJ.values() if v["handle"] == mesh)
            ov = dict(ov, head=ov.get("head", "+z")); share = (d["grip"][2] - float(P[:, 2].min())) / float(np.ptp(P @ a))
        else:
            share = float(B["grip_share"].get(ty, 0.2))
        pr = profile(Pl, tuple(map(float, c)), (tuple(map(float, a)), tuple(map(float, b)), tuple(map(float, zz))), share,
                     ov.get("head"))
        if ty == "flail": pr["head_from"] = "flail29.json (the chain at the haft's tip)"
        oh = old_rule(Pl, tuple(map(float, c)), tuple(map(float, a)), tuple(map(float, b)), tuple(map(float, zz)))
        hv = a if pr.get("head_hi", oh) else -a
        r = {"type": ty, "names": sorted(info["names"]), "heroes": sorted(info["heroes"]), "verts": len(P),
             "length_cm": pr["length_cm"], "axis": axis_name(a), "head": axis_name(hv) if "head_hi" in pr else None,
             "old_head": axis_name(a if oh else -a), "changed": ("head_hi" in pr) and (pr["head_hi"] != oh)}
        if ty == "flail": r["old_head"] = "flail29.json"; r["changed"] = False
        for k in ("handle_cm", "beyond_cm", "head_from", "grip_from_butt", "grip_moved_cm", "grip_width_cm", "head_from_grip_cm",
                  "butt_behind_grip_cm", "head_len_cm", "why"):
            if k in pr: r[k] = pr[k]
        # (the old grip: the same share from the old rule's butt; its width there)
        g_old = share * pr["length_cm"] if oh else pr["length_cm"] - share * pr["length_cm"]
        r["old_grip_width_cm"] = width_at(pr["slices"], g_old)
        allow = float(ov.get("handle_max_cm", HANDLE_CM))
        if "run_under_cm" in pr: r["run_under_cm"] = pr["run_under_cm"]
        r["refused"] = (r.get("grip_width_cm") is None) or (r["grip_width_cm"] >= allow) or ("head_hi" not in pr)
        if ov: r["override"] = ov
        r["slices"] = pr["slices"]
        res[mesh] = r
        print(f"{mesh:34s} {ty:6s} L {r['length_cm']:6.1f} head {r['head']} (old {r['old_head']}{' CHANGED' if r['changed'] else ''}) "
              f"handle {r.get('handle_cm')} grip {r.get('grip_width_cm')} cm (old {r['old_grip_width_cm']}) head {r.get('head_from_grip_cm')} "
              f"past it, {r.get('butt_behind_grip_cm')} behind {r.get('why', '')}")
    # (each class's stand-in for blunt29_clips: the farthest head and the longest butt of its meshes)
    cls = {"1H": [m for m, r in res.items() if r.get("type") in B["one_handed"]], "2H": [m for m, r in res.items() if r.get("type") in B["two_handed"]]}
    stand = {k: [round(max([res[m].get("head_from_grip_cm") or 0 for m in v] or [0]), 0), round(max([res[m].get("butt_behind_grip_cm") or 0 for m in v] or [0]), 0)]
             for k, v in cls.items()}
    rec = {"_note": ("the list of 2026-12-19, PR 9 (pipeline/blender_numpy/blunt_profile30.py on the hero viewer's export): each blunt mesh "
                     "cut in 1 cm slices along its long axis; the handle the longest run under 7.5 cm across, the head the end beyond it; "
                     "'head' the mesh's axis toward the head (Unreal's axes), 'old_head' 979's rule before (the end wider over its last "
                     "10 cm), the grip's width at the hand by each. 'overrides' ({mesh: {head: '+z'}}) is read by 979's blunt frame and "
                     "by this script for a mesh the rule cannot read. 'stand_in' is blunt29_clips.py's HEAD by class: cm from the palm to "
                     "the head's middle, cm of haft behind the palm, the farthest of the class's meshes"),
           "export": os.path.basename(os.path.normpath(export)), "handle_cm": HANDLE_CM, "overrides": overrides, "stand_in": stand,
           "weapons": res}
    os.makedirs(os.path.dirname(os.path.abspath(out_p)), exist_ok=True)
    json.dump(rec, open(out_p, "w", encoding="utf-8"), indent=1)
    print("stand-in", stand, "refused", [m for m, r in res.items() if r.get("refused")])


if __name__ == "__main__":
    main()

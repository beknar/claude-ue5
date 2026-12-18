"""The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md, a PR a piece; C++ RD/RDList29*.cpp):
its stage on `brokenspire` (play stopped; the level is loaded if another is open). Parts (argv, comma separated):
  awning     (PR 2) the square's wall pieces measured on their own vertices: every piece of brokenspire's table named
             Town.Clutter24.Awning*, Town.Clutter24.Banner* (Heaven's too, if any) and Town.Sign, its mesh's LOD 0 read through
             ProceduralMeshLibrary.get_section_from_static_mesh (EditorStaticMeshLibrary's counts read 0 in play) and turned by the piece's
             Adjust into the frame list 24 lays it in. Its lowest quarter of height in 10 cm cells: posts are small clusters of them (none
             wider than 50 cm) covering a fifth of the footprint or less, each reaching up (a triangle from its foot to 30 % of the height
             or more, within 30 cm in plan); their feet the clusters' middles. Written to SourceArt/list29/awning29.json (the bounds, the
             share, the clusters, the feet, why) and to the generator's Awnings29 ("<piece>|<posted>|<foot z>|<share>|<x>,<y>;..."), the
             level saved and read back. The list is written whole each run (idempotent). In play a posted piece stands on its posts' feet,
             its top under the eaves (RDList29a.cpp); rd.Awning29 0 hangs it at its height as list 24 did. No 869 (no new mesh). Its test
             is 884 awning29 -Light (884 awning29h for Heaven's square)
Args: [parts]  e.g.  python ue_exec.py 978_improvements29.py awning"""
import os, sys, gc, json, math, re
import unreal

MAP = "/Game/RandomDungeon/Maps/brokenspire"
PARTS = [p.strip() for p in (sys.argv[1] if len(sys.argv) > 1 else "awning").split(",") if p.strip()]
REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SA = os.path.join(REPO, "claude_ue5", "SourceArt")
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
REPORT = []

AW_RX = re.compile(r"^(Town|Heaven)\.Clutter24\.(Awning|Banner)(_\d+)?$")
AW_CELL = 10.0          # (cm: the footprint's cells, as RDList29a.cpp's)
AW_BAND = 0.25          # (the lowest share of the height the posts are looked for in)
AW_REACH = 0.30         # (a post reaches at least this share of the height)


def generator():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def mesh_points(mesh, adjust):
    """every vertex and triangle of the mesh's LOD 0, the vertices in the piece's frame (through its Adjust)"""
    pts, tris = [], []
    for s in range(mesh.get_num_sections(0)):
        r = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, s)
        vs, ts = r[0], r[1]
        base = len(pts)
        for v in vs:
            p = adjust.transform_location(v)
            pts.append((p.x, p.y, p.z))
        tris.extend(base + int(t) for t in ts)
    return pts, tris


def posts_of(pts, tris):
    """the posts at a piece's bottom: its lowest quarter in 10 cm cells joined by their eight neighbours; posts when every cluster is 50 cm
    or less across, they cover a fifth of the footprint or less and each reaches up; their feet the middles of their own vertices"""
    out = {"vertices": len(pts), "posted": False, "share": 1.0, "clusters": [], "feet": [], "why": ""}
    if len(pts) < 8: out["why"] = "no vertices read"; return out
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]; zs = [p[2] for p in pts]
    x0, x1, y0, y1, z0, z1 = min(xs), max(xs), min(ys), max(ys), min(zs), max(zs)
    h = z1 - z0
    out["bounds"] = [round(x0, 1), round(x1, 1), round(y0, 1), round(y1, 1), round(z0, 1), round(z1, 1)]
    out["foot_z"] = round(z0, 1)
    if h < 60.0 or max(x1 - x0, y1 - y0) < 60.0: out["why"] = "under 60 cm high or wide"; return out
    nx = min(400, int(math.ceil((x1 - x0) / AW_CELL)) + 1); ny = min(400, int(math.ceil((y1 - y0) / AW_CELL)) + 1)
    band = z0 + AW_BAND * h; up = z0 + AW_REACH * h
    cell_of = lambda p: (min(nx - 1, max(0, int((p[0] - x0) // AW_CELL))), min(ny - 1, max(0, int((p[1] - y0) // AW_CELL))))
    cells = {}
    for p in pts:
        if p[2] <= band: cells.setdefault(cell_of(p), 0)
    # (the clusters)
    n = 0
    for c in list(cells):
        if cells[c]: continue
        n += 1; cells[c] = n; st = [c]
        while st:
            a = st.pop()
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    b = (a[0] + dx, a[1] + dy)
                    if b in cells and not cells[b]: cells[b] = n; st.append(b)
    cl = {k: {"lo": [10 ** 6, 10 ** 6], "hi": [-1, -1], "sum": [0.0, 0.0], "n": 0, "reach": False} for k in range(1, n + 1)}
    for c, k in cells.items():
        e = cl[k]; e["lo"] = [min(e["lo"][0], c[0]), min(e["lo"][1], c[1])]; e["hi"] = [max(e["hi"][0], c[0]), max(e["hi"][1], c[1])]
    for p in pts:
        if p[2] <= band:
            e = cl[cells[cell_of(p)]]; e["sum"][0] += p[0]; e["sum"][1] += p[1]; e["n"] += 1
    # (each reaching up: a triangle's edge from a vertex in the band to one at 30 % of the height or more, within 30 cm in plan)
    for i in range(0, len(tris) - 2, 3):
        t = (tris[i], tris[i + 1], tris[i + 2])
        for a in t:
            pa = pts[a]
            if pa[2] > band: continue
            for b in t:
                pb = pts[b]
                if pb[2] >= up and math.hypot(pb[0] - pa[0], pb[1] - pa[1]) <= 30.0: cl[cells[cell_of(pa)]]["reach"] = True
    out["share"] = round(len(cells) / float(nx * ny), 4)
    for k, e in cl.items():
        out["clusters"].append({"cells": [e["hi"][0] - e["lo"][0] + 1, e["hi"][1] - e["lo"][1] + 1], "cm": [(e["hi"][0] - e["lo"][0] + 1) * AW_CELL, (e["hi"][1] - e["lo"][1] + 1) * AW_CELL],
                                "middle": [round(e["sum"][0] / max(e["n"], 1), 1), round(e["sum"][1] / max(e["n"], 1), 1)], "reach": e["reach"]})
    small = all(max(c["cm"]) <= 50.0 for c in out["clusters"])
    reach = all(c["reach"] for c in out["clusters"])
    out["posted"] = bool(out["clusters"]) and small and reach and out["share"] <= 0.2
    out["feet"] = [c["middle"] for c in out["clusters"]] if out["posted"] else []
    out["why"] = "posts" if out["posted"] else ", ".join(w for w, bad in (("a cluster wider than 50 cm", not small), ("a cluster not reaching up", not reach),
                                                                       (f"share {out['share']} over 0.2", out["share"] > 0.2)) if bad) or "no cluster"
    return out


def awning():
    g = generator()
    pcs = {str(k): v for k, v in g.get_editor_property("pieces").items()}
    names = sorted(k for k in pcs if AW_RX.match(k) or k == "Town.Sign")
    assert names, "978 awning: no Town.Clutter24.Awning / Banner piece on brokenspire (963 squares24 clutter first)"
    data = {"_about": "The list of 2026-12-17, PR 2 (978 awning; RD/RDList29a.cpp): the square's wall pieces measured on their own vertices in the "
                      "frame list 24 lays them in (the piece's Adjust): the bounds, the share of the footprint's 10 cm cells holding a vertex of the "
                      "lowest quarter of the height, its clusters (cells and cm across, middle, whether a triangle reaches 30 % of the height from "
                      "it), posted (every cluster 50 cm or less across and reaching up, the share 0.2 or less), the feet (the clusters' middles). "
                      "Written by the stage; the generator's Awnings29 is made from it.", "pieces": {}}
    lines = []
    for nm in names:
        p = pcs[nm]
        mesh = p.mesh
        if not mesh: REPORT.append(f"awning: {nm}: no mesh"); continue
        pts, tris = mesh_points(mesh, p.adjust)
        m = posts_of(pts, tris)
        # (a banner's or a sign's cloth and board hang from the wall by design: only an awning or a canopy stands on posts (the first run
        # found the banners' three hems "posted" and the C++ took them off the wall))
        if m["posted"] and not ("Awning" in nm or "Canopy" in nm): m["posted"] = False; m["why"] = "hung by design (not an awning)"; m["feet"] = []
        m["mesh"] = mesh.get_path_name().split(".")[0]
        m["size"] = [round(p.size.x, 1), round(p.size.y, 1), round(p.size.z, 1)]
        data["pieces"][nm] = m
        feet = ";".join(f"{f[0]:.0f},{f[1]:.0f}" for f in m["feet"])
        lines.append(f"{nm}|{1 if m['posted'] else 0}|{m.get('foot_z', 0.0):.1f}|{m['share']:.3f}|{feet}")
        REPORT.append(f"awning: {nm} ({m['mesh'].split('/')[-1]}, {m['vertices']} vertices): {'POSTED' if m['posted'] else 'no posts'} ({m['why']}), "
                      f"share {m['share']}, {len(m['clusters'])} clusters, feet {m['feet']}")
    g.set_editor_property("awnings29", lines)
    g.modify(); les.save_current_level()
    back = [str(x) for x in generator().get_editor_property("awnings29")]
    assert back == lines, ("978 awning: Awnings29 not read back as written", back, lines)
    out = os.path.join(SA, "list29", "awning29.json")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8", newline="\n") as f: json.dump(data, f, indent=1, ensure_ascii=False); f.write("\n")
    REPORT.append(f"awning: {len(lines)} pieces on the generator's Awnings29 ({sum(1 for l in lines if l.split('|')[1] == '1')} posted), "
                  f"{os.path.relpath(out, REPO)} written, the level saved")


for part in PARTS:
    if part == "awning": awning()
    else: raise RuntimeError(f"978: unknown part {part!r}")

print("978 " + " | ".join(REPORT))
del les, ues, eas
gc.collect()

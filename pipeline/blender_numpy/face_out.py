"""A mesh's parts turned to face outward (used by scenery13_kit.py and port31.py; the list of 2026-12-24)."""
import bmesh, math
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def face_out(bm, skip=()):
    """each connected part of a piece turned to face the way it is seen from (the list of 2026-12-24, PR 2: half the kit's pieces had parts
    wound inside out, and a wall drawn from one side only is seen through): its faces wound alike, then the side from which more rays reach
    the open sky is its front: a stone's and a dome's outside, a bowl's inside. skip: the slots drawn from both sides (leaves, cards). Returns how
    many parts were turned"""
    bm.faces.ensure_lookup_table(); bm.normal_update()
    todo = {f for f in bm.faces if f.material_index not in skip}; turned = 0
    if not todo: return 0
    dirs = [Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))) for e in (0.06, 0.5, 1.0) for a in [k * math.pi / 4 + e for k in range(8)]] + [Vector((0, 0, 1))]
    parts = []
    while todo:
        q = [todo.pop()]; part = list(q)
        while q:
            f = q.pop()
            for ed in f.edges:
                for g in ed.link_faces:
                    if g in todo: todo.discard(g); q.append(g); part.append(g)
        parts.append(part)
    for part in parts: bmesh.ops.recalc_face_normals(bm, faces=part)
    bm.normal_update(); tree = BVHTree.FromBMesh(bm)
    for part in parts:
        part.sort(key=lambda f: -f.calc_area()); score = 0.0
        for f in part[:60]:
            c, n, a = f.calc_center_median(), f.normal, f.calc_area()
            for d in dirs:
                k = n.dot(d)
                if abs(k) < 0.05: continue
                sd = 1.0 if k > 0 else -1.0
                if tree.ray_cast(c + n * sd * 0.002, d)[0] is None: score += sd * a
        if score < 0.0: bmesh.ops.reverse_faces(bm, faces=part); turned += 1
    bm.normal_update()
    return turned

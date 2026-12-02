"""The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md): its stage, by part.

    954_improvements21.py heaven   PR 3 (Heaven's looks and lifts) on brokenspire:
        - Heaven.Stair21: the core's flight with each step's dark nosing on its front 5 cm only, 0.5 cm proud of the step (the stair of
          phase 20 laid the nosing over the whole tread at the step's own height: two faces on one plane, the shimmer the user saw);
        - Heaven.LiftDoor21: a lift door's leaf (brushed steel, 6 cm thick) along its own +Y from 0 to 100 cm and up 100 cm, scaled by
          the code to each landing's half opening; the header over the doors is the same leaf laid flat;
        - the cars sized to the people in them: each Heaven.Car_<k>'s roof over the driver's seat and its floor before the seat traced on
          its own triangles (a mesh laid in the editor's world), the car scaled up (never down) until the tallest townsfolk body seated in
          the Drive clip (its crown CarCrown21 over its root, its feet on the floor) clears the roof by 8 cm; the scale goes into the
          piece's Adjust (every user of the piece takes it: the traffic, the parked cars), its Size from the scaled bounds, and the seat's
          height (the floor, scaled) into the generator's CarSeatZ21; the measures into SourceArt/heaven/cars21.json. Run again it
          measures the scaled car and keeps it (a scale only grows past 1 from the car as 908 made it: the json keeps the base).
    954_improvements21.py glass    PR 5 (DLSS Ultra Performance's windows) on brokenspire: the clear glass (M_HV_GlassClear21: translucent,
        lit as a surface (its reflection), a faint dark tint, 14 % opaque, used with instanced meshes) and a see-through copy of each of
        Heaven's six window pieces (<piece>.See21: Modern, Modern2, Modern3 x WallWindow, WallWindow2), the same boxes as 908's with the
        glass pane 1 cm thin in the clear glass. The town lays them in Heaven's buildings (not the skyscrapers, not the research facility)
        while DLSS Ultra Performance is the upscaler (RDTownPlan.cpp, BldUp21).
Run on the editor with any level open (it opens brokenspire and saves it)."""
import os, sys, json, importlib
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import heaven_kit as hk; importlib.reload(hk)

V = unreal.Vector
EAL = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MAP = "/Game/RandomDungeon/Maps/brokenspire"
SA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt"))
REPORT = []


def gen():
    if not ues.get_editor_world().get_path_name().startswith(MAP + "."): les.load_level(MAP)
    return next(a for a in eas.get_all_level_actors() if isinstance(a, unreal.RDDungeonGenerator))


def set_pieces(g, add):
    pcs = g.get_editor_property("pieces")
    for k, p in add.items(): pcs[unreal.Name(k)] = p
    g.set_editor_property("pieces", pcs)


def raw(mesh, collision=False):
    p = unreal.RDPiece(); p.mesh = mesh; p.adjust = unreal.Transform()
    b = mesh.get_bounding_box()
    p.size = V(b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z)
    p.collision = collision
    return p


def trace(w, a, b, ignore):
    h = unreal.SystemLibrary.line_trace_single(w, a, b, unreal.TraceTypeQuery.ECC_VISIBILITY, True, ignore, unreal.DrawDebugTrace.NONE, True)
    t = h.to_tuple() if h else None
    return t[4].z if t and t[0] else None


def heaven(g):
    mats = hk.materials()
    B = lambda n, parts: hk.boxes(n, parts, mats)
    add = {}
    # ---- the stair: 15 steps of 20 by 40 over 300 rise, 250 wide; each step's nosing on its front 5 cm, 0.5 cm over the tread
    steps = [(40 * i, 40 * (i + 1), -125, 125, 0, 20 * (i + 1), "concrete") for i in range(15)]
    steps += [(40 * i, 40 * i + 5, -124, 124, 20 * (i + 1), 20 * (i + 1) + 0.5, "dark") for i in range(15)]
    add["Heaven.Stair21"] = raw(B("SM_HV_Stair21", steps), collision=True)
    # ---- a lift door's leaf: brushed steel along +Y 0..100, up 0..100, 6 thick, a dark seam down its free edge
    add["Heaven.LiftDoor21"] = raw(B("SM_HV_LiftDoor21", [(-3, 3, 0, 99, 0, 100, "steel"), (-3.2, 3.2, 99, 100, 0, 100, "dark")]))
    set_pieces(g, add)
    REPORT.append(f"heaven: {', '.join(sorted(add))}")
    cars(g)


BAY_CM = 580.0


def cars(g):
    # (the crown over the seat measured in play, not guessed: 884 cars21 (test_h21a) read the seated drivers' and riders' head bones 151
    # to 164 cm over the road with the seat at the car's floor (-0.3 cm); the first guess, 146 cm, left heads through four roofs. The
    # head bone is under the crown's top: 12 cm clear over it)
    crown = 164.0; clear = 12.0
    g.set_editor_property("car_crown21", crown)
    path = os.path.join(SA, "heaven", "cars21.json")
    old = json.load(open(path, encoding="utf-8")) if os.path.exists(path) else {}
    pcs = g.get_editor_property("pieces")
    w = ues.get_editor_world()
    out = {"crown_cm": crown, "clear_cm": clear, "cars": {}}
    seats = g.get_editor_property("car_seat_z21"); bodies = {}
    ds = g.get_editor_property("driver_seat23"); bs = g.get_editor_property("bus_seat23")
    for k in range(1, 7):
        nm = f"Heaven.Car_{k}"
        p = pcs.get(unreal.Name(nm))
        if not p or not p.mesh: continue
        # (the base: the car as 908 made it, its own Adjust's scale; kept in the json so a second run starts from it)
        o_ = old.get("cars", {}).get(nm, {})
        base, bt = o_.get("base_scale"), o_.get("base_translation")
        adj = p.adjust; sc = adj.scale3d; tr = adj.translation
        if base is None or bt is None: base, bt = [sc.x, sc.y, sc.z], [tr.x, tr.y, tr.z]
        a = eas.spawn_actor_from_object(p.mesh, V(0, 0, 0))
        a.set_actor_transform(unreal.Transform(V(*bt), adj.rotation.rotator(), V(*base)), False, False)
        a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
        b = p.mesh.get_bounding_box()
        # (the size in the piece's frame, through its Adjust's turn: the cars' meshes face +Y and their Adjust turns them to +X. Read in
        # the mesh's axes, the first run wrote every car's size a quarter turned: the 12.4 m bus "288 cm long", so the traffic laid no
        # bus (heaven23_buses) and parked it in a car's bay (heaven19_parking))
        rot = adj.rotation.rotator()
        cs_ = [V(x * base[0], y * base[1], z * base[2]).rotate(rot) for x in (b.min.x, b.max.x) for y in (b.min.y, b.max.y) for z in (b.min.z, b.max.z)]
        size0 = V(max(c.x for c in cs_) - min(c.x for c in cs_), max(c.y for c in cs_) - min(c.y for c in cs_), max(c.z for c in cs_) - min(c.z for c in cs_))
        L = size0.x; Wd = size0.y
        bus = L > 900.0
        sx, sy = (bs.x, bs.y) if bus else (ds.x, ds.y)
        seat = V(L * sx, Wd * sy, 0.0)
        # (from the box's middle: the piece is centred on its footprint by its Adjust)
        o, e = a.get_actor_bounds(False)
        seat = V(o.x + seat.x, o.y + seat.y, 0.0)
        fwd = V(seat.x + (L * 0.12 if not bus else 60.0), seat.y, 0.0)
        top = o.z + e.z
        # (traced on the car alone, not the world at the origin (PR #173's review: the road or another thing there could answer))
        def on_car(p0, p1):
            # (a bool UFUNCTION with out parameters hands Python its outs, (location, normal, bone, hit), when true and None when false: read
            # as (bool, location, ...) the roof came out as the normal's -1 and the floor as its 1)
            h = a.static_mesh_component.line_trace_component(p0, p1, True, False, False)
            return h[0].z if h else None
        roof = on_car(V(seat.x, seat.y, 60.0), V(seat.x, seat.y, top + 50.0))
        floor = on_car(V(fwd.x, fwd.y, 55.0), V(fwd.x, fwd.y, -20.0))
        a.destroy_actor()
        if floor is None or floor > 70.0: floor = 20.0
        if roof is None: roof = top
        need = max(1.0, (floor + crown + clear) / max(roof, 1.0)) if not bus else 1.0
        # (scaled about the ground: the floor and roof scale with it; at most x1.25 (measured at the seat the cars needed x1.4 to x1.5:
        # 6.5 m long, 3.1 m wide, out of the 6 m bays (heaven19_parking parked none) and over the 3 m lanes); the rest of the fit by the
        # seated body, no smaller than 0.75: at 0.8 a driver in Car_2 had 7.9 cm under its roof)
        s = min(need, 1.25)
        body = 1.0 if bus else max(0.75, min(1.0, (roof * s - clear - floor * s) / crown))
        # (PR #173's review: grown past a bay's length (2 tiles less 20 cm, 580 cm: the parked kinds' rule) a car is never parked, and
        # at x1.25 four kinds of five were: grown only to the bay's length where its people then stay 0.72 of their size or more)
        if not bus:
            sb = min(s, BAY_CM / max(L, 1.0))
            body_b = (roof * sb - clear - floor * sb) / crown
            if sb < s and body_b >= 0.72: s, body = sb, min(1.0, body_b)
        p.adjust = unreal.Transform(V(bt[0] * s, bt[1] * s, bt[2] * s), adj.rotation.rotator(), V(base[0] * s, base[1] * s, base[2] * s))
        p.size = V(size0.x * s, size0.y * s, size0.z * s)
        pcs[unreal.Name(nm)] = p
        # (the bus keeps its own seat height (BusSeat23): its floor found under the seat is its underbody's, not where its people sit)
        if not bus: seats[unreal.Name(nm)] = floor * s
        elif unreal.Name(nm) in seats: seats.pop(unreal.Name(nm))
        bodies[unreal.Name(nm)] = body
        out["cars"][nm] = {"base_scale": base, "base_translation": bt, "length_cm": round(L, 1), "roof_at_seat_cm": round(roof, 1), "floor_cm": round(floor, 1), "bus": bus,
                           "scale": round(s, 3), "body_scale": round(body, 3), "seat_z_cm": round(floor * s, 1), "crown_z_cm": round(floor * s + crown * body, 1), "roof_scaled_cm": round(roof * s, 1)}
    g.set_editor_property("pieces", pcs)
    g.set_editor_property("car_seat_z21", seats)
    g.set_editor_property("car_body_scale21", bodies)
    with open(path, "w", encoding="utf-8", newline="\n") as f: json.dump(out, f, indent=1)
    REPORT.append("cars: " + "; ".join(f"{k} x{v['scale']} body x{v['body_scale']} (roof {v['roof_at_seat_cm']}, floor {v['floor_cm']})" for k, v in out["cars"].items()))


def clear_glass():
    path = "/Game/RandomDungeon/Heaven/List21/M_HV_GlassClear21"
    MEL = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools()
    # (lit per pixel as a surface, so the glass shows its reflection: the engine's TLM_SurfacePerPixelLighting; set on a material made before too)
    def lit(m_):
        try: m_.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); return True
        except Exception as e: REPORT.append(f"glass: lighting mode not set ({e})"); return False
    if EAL.does_asset_exist(path):
        m = unreal.load_asset(path)
        if lit(m): MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
        return m
    m = AT.create_asset("M_HV_GlassClear21", "/Game/RandomDungeon/Heaven/List21", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    lit(m)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    def const(v, x, y):
        n = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, x, y); n.set_editor_property("r", v); return n
    c = MEL.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -400, -200)
    c.set_editor_property("constant", unreal.LinearColor(0.03, 0.05, 0.07, 1.0))
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(const(0.7, -400, 0), "", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(const(0.05, -400, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(const(0.14, -400, 200), "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(m)
    EAL.save_loaded_asset(m, False)
    st = MEL.get_statistics(m)
    REPORT.append(f"glass: M_HV_GlassClear21 made ({st.num_pixel_shader_instructions} pixel instructions)")
    return m


def glass(g):
    mats = hk.materials()
    mats["glassclear"] = clear_glass()
    H = 151.0
    add = {}
    walls = {"Modern": ("concrete", ""), "Modern2": ("stone", "2"), "Modern3": ("brick", "3")}
    for setn, (wall, sfx) in walls.items():
        w1 = wall if setn != "Modern" else "concrete"
        w2 = wall if setn != "Modern" else "dark"
        add[f"{setn}.WallWindow.See21"] = hk.boxes(f"SM_HV{sfx}_Window_See21", [(-20, 20, -H, H, 0, 90, w1), (-20, 20, -H, H, 262, 300, w1),
                                                                             (-20, 20, -H, -122, 90, 262, w1), (-20, 20, 122, H, 90, 262, w1),
                                                                             (-0.5, 0.5, -122, 122, 90, 262, "glassclear"), (-7, 7, -4, 4, 90, 262, "steel"), (-7, 7, -122, 122, 174, 180, "steel")], mats)
        add[f"{setn}.WallWindow2.See21"] = hk.boxes(f"SM_HV{sfx}_GlassWall_See21", [(-20, 20, -H, H, 0, 18, w2), (-20, 20, -H, H, 284, 300, w2),
                                                                                   (-10, 10, -H, -146, 18, 284, "steel"), (-10, 10, 146, H, 18, 284, "steel"),
                                                                                   (-0.5, 0.5, -146, 146, 18, 284, "glassclear"), (-8, 8, -3, 3, 18, 284, "steel")], mats)
    pcs = g.get_editor_property("pieces")
    for k, mesh in list(add.items()):
        base = pcs.get(unreal.Name(k[:-len(".See21")]))
        assert base and base.mesh, f"954 glass: no {k[:-6]} (908 first)"
        p = raw(mesh, collision=base.collision); p.adjust = base.adjust; p.size = base.size
        add[k] = p
    set_pieces(g, add)
    REPORT.append(f"glass: {len(add)} see-through windows ({', '.join(sorted(add))})")


PARTS = {"heaven": heaven, "glass": glass}
args = sys.argv[1:] or ["heaven"]
g = gen()
for t in args[0].split(","): PARTS[t](g)
g.modify(); les.save_current_level()
for l in REPORT: print("954", l)
del g
import gc; gc.collect()

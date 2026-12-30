"""988 loot[=<the pictures' folder>] [again]: the bunkers' treasure and her guns (the list of 2026-12-28, docs/improvements34_plan.md, PR 13) on every map of the
game, from SourceArt/list34/bunker_loot34.json; RD/RDGuns34.cpp plays them.
- the five arms of rustarms34.py imported under /Game/RandomDungeon/Bunker34/Arms (`again`: over the old ones); the others are list 32's (985 survivors)
- `guns` and `set_gun`: for every quality the map has, each hero who has a Crossbow: a copy of her Crossbow's fit (its clip, its hold) with the gun's mesh held where the
  crossbow was, the damage from the same tiers' ranged weapons (the json's note), the magazine and what it is as a club (her rusty club's clips and blow, the gun
  turned round and held by its barrel)
- `blades`, `shields`, `armour`, `wraps` copies of their likes; `things`, their recipes at the anvil and the blueprints that teach some of them; the charms; the set
- `stock`: what is there already (the wasteland's rusty weapons and scrap) given a weight in a bunker
Everything of its own is taken out first and made anew. Run it after any stage that writes a map's items anew (910, 905, 945 items, 978 placeloot, 979 potions and wards,
954 sea, 984 goods, 979 blunt), after 985 survivors and 985 things (whose rusty weapons it reads), then 979 types,resist, then 869."""
import gc, importlib, json, os, sys, unreal
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import foes32_ue as F
import things32_ue as TH
EAL = unreal.EditorAssetLibrary; ML = unreal.MathLibrary; MAPS = "/Game/RandomDungeon/Maps/"; V = unreal.Vector
SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt")); L34 = os.path.join(SA, "list34"); BANDS = TH.BANDS
frame = TH.frame
READY = "/Game/RandomDungeon/List32/Audio/SW_Gun_"


def jread(*p): return json.load(open(os.path.join(SA, *p), encoding="utf-8"))
def key_of(name): return "".join(c for c in name.replace("'", " ").title() if c.isalnum())
def load(p):
    a = unreal.load_asset(p) if EAL.does_asset_exist(p) else None; assert a, ("not in the project", p); return a
def ue(p): return V(float(p[0]), -float(p[1]), float(p[2]))          # (the arms' records are Blender's)
def nm(n): return unreal.Name(n)
def put(o, **k):
    for a, v in k.items(): o.set_editor_property(a, v)
    return o


def arms(J, again):
    """{name: (mesh, its record)} of both sets"""
    A32 = {k: v for k, v in jread("list32", "rustarms32.json").items() if k != "_"}; out = {k: (load(J["arms"]["list32"] + k), v) for k, v in A32.items()}
    p = os.path.join(L34, "rustarms34.json"); assert os.path.exists(p), ("run rustarms34.py in Blender first: no", p)
    own = {k: v for k, v in jread("list34", "rustarms34.json").items() if k != "_"}; dst = J["arms"]["own"]
    mi = F.material(J["arms"]["material"], dst, os.path.join(L34, "tex", "arms"), "T_Rust_Arms34", again=again)
    for k, v in own.items():
        m = F.static(os.path.join(L34, v["fbx"]), dst, "SM_Rust_" + k, again, solid=False); F.dress(m, lambda slot: mi); out[k] = (m, v)
    want = {x["mesh"] for k in ("guns", "blades", "shields") for x in J[k]}; assert want <= set(out), ("no such arm", sorted(want - set(out)))
    return out


def sets_of_sounds(g, J):
    t = g.get_editor_property("sounds"); n = 0
    for key, (wave, many, vol, pitch, inner, fall) in J["sounds"]["waves"].items():
        s = unreal.RDSoundSet(); put(s, sounds=[load(f"{READY}{wave}_{i + 1:02d}") for i in range(many)], volume=vol, pitch=pitch, pitch_variation=0.04, inner_radius=float(inner), falloff_distance=float(fall)); t[nm(key)] = s; n += 1
    have = {str(k): k for k in t.keys()}; lost = []
    for key, like in J["sounds"]["copies"].items():
        if like in have: s = unreal.RDSoundSet(); s.import_text(t[have[like]].export_text()); t[nm(key)] = s; n += 1
        else: lost.append(like)
    g.set_editor_property("sounds", t); return n, lost


def part_of(d):
    """seconds of clip a blow of this weapon plays, the mean over its clips"""
    A = list(d.get_editor_property("attacks")); S = list(d.get_editor_property("attack_starts")); E = list(d.get_editor_property("attack_ends")); L = []
    for i, a in enumerate(A):
        e = E[i] if i < len(E) and E[i] > 0 else (a.get_play_length() if a else 1.0); L.append(max(e - (S[i] if i < len(S) else 0.0), 0.1))
    return sum(L) / len(L) if L else 1.0
def cycle_of(d): return part_of(d) / max(d.get_editor_property("play_rate"), 0.05)
def fits(it): return {str(f.get_editor_property("hero")): f.get_editor_property("weapon") for f in it.get_editor_property("weapon_fits")}
def copy(d): n = type(d)(); n.import_text(d.export_text()); return n
def onto_hand(Fn, Fo, grip):
    """the new mesh held where the old one was: grip' = inverse(Fn) x Fo x grip (things32_ue.py's)"""
    return ML.compose_transforms(ML.compose_transforms(ML.invert_transform(Fn), Fo), grip)
def turned(a, grip):
    """the hold turned in her hand, about the grip, until the barrel (+X) lies along `a`"""
    return ML.compose_transforms(unreal.Transform(location=V(0, 0, 0), rotation=ML.make_rot_from_xz(V(*a), V(0, 0, 1)), scale=V(1, 1, 1)), grip)
def fit_of(hero, d): return put(unreal.RDWeaponFit(), hero=nm(hero), weapon=d)


class Map:
    """one map's generator being given the treasure"""
    def __init__(s, g, J, A, tex, frames, template, fx):
        s.g, s.J, s.A, s.tex, s.frames, s.fx, s.T = g, J, A, tex, frames, fx, template; s.lacks = []; s.added = []; s.recipes = []; s.charms = {}; s.looks = {}; s.set = {}; s.made = {}
        names = [x["name"] for k in ("guns", "blades", "shields", "armour", "wraps", "things") for x in J[k]] + [J["set_gun"]["name"]]; B = J["blueprint"]
        s.prints = [x["name"] for x in J["things"] if x.get("blueprint")] + [x["name"] for x in B["more"]]
        s.mine = {b + n for n in names for b in BANDS} | {n + B["suffix"] for n in s.prints}
        s.its = [i for i in g.get_editor_property("items") if str(i.get_editor_property("name")) not in s.mine]; s.by = {str(i.get_editor_property("name")): i for i in s.its}
        for n in {x["like"] for x in J["things"] if x["like"]} | {B["like"]}:
            if n in s.by: template.setdefault(n, s.by[n].export_text())

    def mark(s, it, x, name, k, gun=False):
        """what every one of them is: in no draw but a bunker's; its tiers the first quality's and 5 more a quality; a piece of the set"""
        put(it, name=nm(name), looks=x["looks"], weight=0.0, bunker34=True, bunker_weight34=float(x["weight"]), gun34=bool(gun or x.get("gun")))
        if x["icon"] in s.tex: it.set_editor_property("icon", nm(x["icon"]))
        if x.get("tiers"): it.set_editor_property("tiers", [int(t) + 5 * k for t in x["tiers"]])
        if "piece" in x: s.set[name] = int(x["piece"])
        s.added.append(it); s.made[name] = it

    def banded(s, x, like):
        for k, b in enumerate(BANDS):
            l = s.by.get(b + like)
            if l: yield k, b, l
            elif not b: s.lacks.append(f"{x['name']} (no {like})")

    # ---- the guns
    def gun(s, x, by_set=None):
        J, X = s.J, by_set or x; mesh, rec = s.A[x["mesh"]]; fr = s.frames[key_of(J["hold"])]; Fo = frame(fr["origin"], fr["x"], fr["y"]); Fn = frame((0, 0, 0), (1, 0, 0), (0, 1, 0)); mz = rec["muzzle_cm"]; flame = bool(x.get("flame")); fx = s.fx; n = 0
        # (turned round, held by its barrel: as a club; the rusty club's own mesh has its haft along +X and its edge along +Z)
        Fc = frame((mz[0] * J["club"]["barrel_share"], 0, mz[2]), (-1, 0, 0), (0, 0, 1)); Fk = frame((0, 0, 0), (1, 0, 0), (0, 0, 1))
        for k, b, hold in s.banded(X, J["hold"]):
            basis = [s.by[b + q] for q in x["basis"] if b + q in s.by]
            if not basis: s.lacks.append(f"{b}{X['name']} (no {x['basis']})"); continue
            name = b + X["name"]; F_ = []; dur, spd, dmg = [], [], []
            for hero, d0 in fits(hold).items():
                bs = [fits(q)[hero] for q in basis if hero in fits(q)]
                club = s.by.get(b + J["club"]["by_hero"].get(hero, "?")); cd = fits(club).get(hero) if club else None
                if not bs or not cd: s.lacks.append(f"{name} for the {hero} (basis {len(bs)}, club {bool(cd)})"); continue
                d = copy(d0); seg = part_of(d0); rate = max(0.35, min(2.6, seg / x["cycle"])); c = seg / rate; M, R = x["magazine"], x["reload"]
                dps = sum(q.get_editor_property("damage") / cycle_of(q) for q in bs) / len(bs); D = dps * (M * c + R) / M * x["k"]
                # (as much hurt in its life as its likes, less for the rust)
                life = sum(q.get_editor_property("damage") * q.get_editor_property("durability") for q in bs) / len(bs) * J["durability"]
                D *= X.get("damage", 1.0) if by_set else 1.0; life *= X.get("durability", 1.0) if by_set else 1.0
                likes = sum(q.get_editor_property("damage") for q in bs) / len(bs); rating = sum(q.get_editor_property("damage_rating") for q in bs) / len(bs)
                du = float(max(round(life / D), 12)); sr = max(1, min(10, round(1 + (1.6 - c) * 9 / 1.05))); dr = max(1, min(10, round(rating * D / max(likes, 1.0)))); dur.append(du); spd.append(sr); dmg.append(dr)
                fl = J["fx"]["flame_flash" if flame else "flash"]
                put(d, name=nm(name), item=nm(name), mesh=mesh, grip=turned(J["aim_turn"][hero], onto_hand(Fn, Fo, d0.get_editor_property("grip"))), damage=D, durability=du, play_rate=rate, reach=float(x["reach"]), speed_rating=sr, damage_rating=dr, weapon_type="ranged gun", sound_key=nm(x["sound"]),
                    damage_type=unreal.RDDamageType.FIRE if flame else unreal.RDDamageType.PIERCE, bolt_speed=float(x["speed"]), bolt_turn_rate=0.0, bolt_splash=0.0, bolt_range=0.0, bolt_stick_seconds=3.0 if x["draw_bolt"] else 0.0, show_loaded_bolt=False,
                    bolt_from_weapon=True, bolt_muzzle=ue(mz), bolt_effect=None if x["draw_bolt"] or flame else fx["tracer"], bolt_effect_scale=float(J["fx"]["tracer_scale"]), bolt_core_effect=None, burst_effect=None if flame else fx["hit"], burst_effect_scale=float(J["fx"]["hit_scale"]),
                    spell_light_color=unreal.LinearColor(fl[0], fl[1], fl[2], 1.0), spell_light_intensity=float(J["fx"]["flame_flash_strength" if flame else "flash_strength"]))
                if x["icon"] in s.tex: d.set_editor_property("icon", nm(X["icon"]))
                assert d.get_editor_property("spell") and d.get_editor_property("bolt_mesh"), (name, hero, "the Crossbow's fit is no crossbow")
                G = unreal.RDGun34(); put(G, magazine=int(M), reload_seconds=float(R), shell=nm(x["shell"]), pellets=int(x.get("pellets", 1)), spread=float(x.get("spread", 0.0)), flame=flame, flame_angle=float(x.get("angle", 22.0)), draw_bolt=bool(x["draw_bolt"]), noise_m=float(x["noise"]),
                    reload_sound=nm("Player.Reload34"), muzzle_effect=fx["flame_muzzle" if flame else "muzzle"], muzzle_scale=float(J["fx"]["flame_muzzle_scale" if flame else "muzzle_scale"]), flame_effect=fx["flame"] if flame else None, flame_scale=float(J["fx"]["flame_scale"]),
                    club_attacks=list(cd.get_editor_property("attacks")), club_starts=list(cd.get_editor_property("attack_starts")), club_ends=list(cd.get_editor_property("attack_ends")), club_hits=list(cd.get_editor_property("hit_times")), club_rate=cd.get_editor_property("play_rate"),
                    club_reach=cd.get_editor_property("reach"), club_arc=cd.get_editor_property("arc"), club_damage=cd.get_editor_property("damage") * J["club"]["damage"], club_grip=onto_hand(Fc, Fk, cd.get_editor_property("grip")), club_sound=nm(J["club"]["sound"]))
                if x.get("reload_clip"): G.set_editor_property("reload_clip", load(x["reload_clip"][hero]))
                d.set_editor_property("gun34", G); F_.append(fit_of(hero, d)); n += 1
            if not F_: continue
            it = copy(hold); put(it, weapon_fits=F_, durability=sum(dur) / len(dur), speed_rating=round(sum(spd) / len(spd)), damage_rating=round(sum(dmg) / len(dmg)), weapon_type="ranged gun")
            s.mark(it, dict(X, tiers=X["tiers"]), name, k, gun=True)
        return n

    # ---- the rest of her gear
    def blade(s, x):
        mesh, _ = s.A[x["mesh"]]; ky = key_of(x["like"]); assert ky in s.frames, ("no frame of", x["like"], ky); fr = s.frames[ky]; Fo = frame(fr["origin"], fr["x"], fr["y"]); Fn = frame((0, 0, 0), (1, 0, 0), (0, 0, 1)); n = 0
        for k, b, l in s.banded(x, x["like"]):
            it = copy(l); name = b + x["name"]; F_ = []; it.set_editor_property("durability", it.get_editor_property("durability") * x["durability"])
            for hero, d in fits(l).items():
                put(d, name=nm(name), item=nm(name), mesh=mesh, damage=d.get_editor_property("damage") * x["damage"], durability=d.get_editor_property("durability") * x["durability"], grip=onto_hand(Fn, Fo, d.get_editor_property("grip")))
                if x["icon"] in s.tex: d.set_editor_property("icon", nm(x["icon"]))
                F_.append(fit_of(hero, d)); n += 1
            it.set_editor_property("weapon_fits", F_); s.mark(it, x, name, k)
        return n

    def shield(s, x):
        mesh, _ = s.A[x["mesh"]]; n = 0
        def mid(m, yaw):
            """mesh -> 865's shield frame (its middle, its face +Y, its top +Z), how deep it is that way"""
            b = m.get_bounding_box(); c = (b.min + b.max) * 0.5
            return ML.compose_transforms(unreal.Transform(c * -1.0, unreal.Rotator(0, 0, 0), V(1, 1, 1)), unreal.Transform(V(0, 0, 0), unreal.Rotator(roll=0, pitch=0, yaw=yaw), V(1, 1, 1))), (b.max.x - b.min.x) if yaw else (b.max.y - b.min.y)
        for k, b, l in s.banded(x, x["like"]):
            it = copy(l); name = b + x["name"]; F_ = []; put(it, durability=it.get_editor_property("durability") * x["durability"], amount=min(it.get_editor_property("amount") + x.get("amount", 0.0), 0.6))
            for hero, d in fits(l).items():
                old = d.get_editor_property("off_hand_mesh"); assert old, (x["like"], hero); So, do = mid(old, 0.0); Sn, dn = mid(mesh, 90.0)          # (the sign's face is its +X: turned to +Y)
                # (865's rule: a deeper one stands farther out from her forearm)
                out = max(6.0, dn * 0.4 + 2.0) - max(6.0, do * 0.4 + 2.0); Sn = ML.compose_transforms(Sn, unreal.Transform(V(0, out / 0.8, 0), unreal.Rotator(0, 0, 0), V(1, 1, 1)))
                put(d, name=nm(name), item=nm(name), off_hand_mesh=mesh, off_hand_grip=onto_hand(ML.invert_transform(Sn), ML.invert_transform(So), d.get_editor_property("off_hand_grip"))); F_.append(fit_of(hero, d)); n += 1
            it.set_editor_property("weapon_fits", F_); s.mark(it, x, name, k)
        return n

    def armour(s, x):
        mt = load(x["material"])
        for k, b, l in s.banded(x, x["like"]):
            it = copy(l); name = b + x["name"]; put(it, amount=min(it.get_editor_property("amount") + x["amount"], 0.85), durability=it.get_editor_property("durability") * x["durability"]); s.looks[name] = mt; s.mark(it, x, name, k)

    def wraps(s, x):
        hero = next((h for h in s.g.get_editor_property("heroes") if str(h.get_editor_property("name")) == x["hero"]), None); own = next((w for w in hero.get_editor_property("weapons") if str(w.get_editor_property("name")) == "Fists"), None) if hero else None
        if not own: s.lacks.append(f"{x['name']} (no Fists of the {x['hero']})"); return
        for k, b, l in s.banded(x, x["like"]):
            q = fits(l).get(x["hero"])
            if not q: s.lacks.append(f"{b}{x['name']} (the {x['like']} has no fit of hers)"); continue
            name = b + x["name"]; d = copy(own); du = q.get_editor_property("durability") * x["durability"]
            put(d, name=nm(name), item=nm(name), label="", damage=q.get_editor_property("damage") / cycle_of(q) * cycle_of(own) * x["damage"], durability=du, damage_type=getattr(unreal.RDDamageType, x["type"].upper()), weapon_type="unarmed", speed_rating=q.get_editor_property("speed_rating"), damage_rating=q.get_editor_property("damage_rating"))
            if x["icon"] in s.tex: d.set_editor_property("icon", nm(x["icon"]))
            it = copy(l); put(it, weapon_fits=[fit_of(x["hero"], d)], durability=du, weapon_type="unarmed"); s.mark(it, x, name, k)

    # ---- the things, what they are made from, what teaches it
    def thing(s, x):
        it = unreal.RDItemDef()
        if x["like"]: assert x["like"] in s.T, ("nothing to copy for", x["name"], x["like"]); it.import_text(s.T[x["like"]])
        b = x.get("buff") or ["None", 0, 0]
        put(it, kind=getattr(unreal.RDItemKind, x["kind"]), tiers=[], found_max=int(x.get("found_max", 1)), buff_kind=nm(b[0]), buff_amount=float(b[1]), buff_seconds=float(b[2]))
        for k in ("amount", "seconds"):
            if k in x: it.set_editor_property(k, float(x[k]))
        if x.get("ring_kind"):
            put(it, ring_kind=getattr(unreal.RDRingKind, x["ring_kind"]), icon=nm("cave_lucky_stone"))          # (that picture until its own is there)
        if x.get("charm"): s.charms[x["name"]] = put(unreal.RDCharm16(), good=nm(x["charm"][0]), good_amount=float(x["charm"][1]))
        s.mark(it, x, x["name"], 0)

    def recipe(s, name, parts, many, have):
        ps = []
        for lab, any_of, n in parts:
            ok = [a for a in any_of if a in have]
            if not ok: s.lacks.append(f"{name}'s recipe (no {lab})"); return
            ps.append(put(unreal.RDRecipePart(), label=lab, any_of=[nm(a) for a in ok], count=int(n)))
        s.recipes.append(put(unreal.RDRecipe(), item=nm(name), station=nm("None"), tier=0, parts=ps, makes34=int(many)))

    def all(s):
        J, g = s.J, s.g; n = sum(s.gun(x) for x in J["guns"]); sg = J["set_gun"]; n += s.gun(next(x for x in J["guns"] if x["name"] == sg["of"]), sg); nb = sum(s.blade(x) for x in J["blades"]); ns = sum(s.shield(x) for x in J["shields"])
        [s.armour(x) for x in J["armour"]]; [s.wraps(x) for x in J["wraps"]]; [s.thing(x) for x in J["things"]]; have = set(s.by) | set(s.made); B = J["blueprint"]
        for x in J["things"]:
            if x.get("recipe"): s.recipe(x["name"], x["recipe"][0], x["recipe"][1], have)
        for x in B["more"]: s.recipe(x["name"], x["parts"], 1, have)
        for x in [dict(name=x["name"], weight=x["blueprint"], gun=x.get("gun", False)) for x in J["things"] if x.get("blueprint")] + B["more"]:
            it = unreal.RDItemDef(); assert B["like"] in s.T, ("nothing to copy for a blueprint", B["like"]); it.import_text(s.T[B["like"]]); put(it, kind=unreal.RDItemKind.RECIPE, teaches=nm(x["name"]), tiers=[], found_max=1)
            s.mark(it, dict(weight=x["weight"], icon=B["icon"], gun=x["gun"], looks=f"a drawing that shows how the {x['name'].lower()} is made at an anvil" if not x["name"].endswith("s") else f"a drawing that shows how {x['name'].lower()} are made at an anvil"), x["name"] + B["suffix"], 0)
        lost = []
        for q, w in J["stock"].items():
            hit = [b + q for b in BANDS if b + q in s.by]; [s.by[h].set_editor_property("bunker_weight34", float(w)) for h in hit]; lost += [] if hit else [q]
        g.set_editor_property("items", s.its + s.added); g.set_editor_property("recipes", [r for r in g.get_editor_property("recipes") if not s.own_recipe(r)] + s.recipes)
        tg = [str(l) for l in g.get_editor_property("trade_goods16") if str(l).split("|")[0] not in s.mine]; g.set_editor_property("trade_goods16", tg + [f"{x['name']}|{int(x['value'])}" for x in J["things"] if x.get("value")] + [f"{n}{B['suffix']}|{B['value']}" for n in s.prints])
        for prop, new in (("charms16", s.charms), ("weapon_looks16", s.looks)):
            m = g.get_editor_property(prop); [m.pop(k) for k in [k for k in m.keys() if str(k) in s.mine]]
            for k, v in new.items(): m[nm(k)] = v
            g.set_editor_property(prop, m)
        g.set_editor_property("set34", {nm(k): v for k, v in s.set.items()}); g.set_editor_property("set_bonus34", {int(k): put(unreal.RDCharm16(), good=nm(v[0]), good_amount=float(v[1])) for k, v in J["set_bonus"].items()})
        put(g, bunker_loot_share34=float(J["loot_share"]), bunker_shell_share34=float(J["shell_share"])); ns_, no = sets_of_sounds(g, J)
        ua = g.get_editor_property("ui_art")
        for k, t in s.tex.items(): ua[nm(k)] = put(unreal.RDUIArt(), texture=t, border=unreal.Vector4(0, 0, 0, 0), inner=unreal.Vector4(0, 0, 1, 1))
        g.set_editor_property("ui_art", ua)
        return f"{len(s.added)} items ({n} guns' fits, {nb} blades', {ns} shields'), {len(s.recipes)} recipes, {len(s.prints)} blueprints, {len(s.set)} pieces of the set, {ns_} sound sets" + (f"; stock NOT there: {lost}" if lost else "") + (f"; sounds NOT there: {no}" if no else "")

    def own_recipe(s, r):
        """a recipe this stage made (of a thing of its own; the Pipe Rifle too)"""
        return str(r.get_editor_property("item")) in s.mine


def run(P, folder="", again=False):
    J = jread("list34", "bunker_loot34.json"); frames = jread("random_dungeon_magic5", "weapon_frames.json")["weapons"]; assert not folder or os.path.isdir(folder), ("no folder", folder)
    names = {x["icon"] for k in ("guns", "blades", "shields", "armour", "wraps", "things") for x in J[k]} | {J["set_gun"]["icon"], J["blueprint"]["icon"]}
    A = arms(J, again); tex = TH.pictures(names, folder); fx = {k: load(J["fx"][k]) for k in ("tracer", "muzzle", "hit", "flame", "flame_muzzle")}; template = {}
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem); rows = []
    only = [m for m in os.environ.get("RD_LOOT34_MAPS", "").split("+") if m]          # (one map alone, for a test)
    for m in only or J["maps"]:
        if not EAL.does_asset_exist(MAPS + m): P(f"no map {m}"); continue
        gc.collect(); unreal.SystemLibrary.execute_console_command(None, "obj gc"); assert les.load_level(MAPS + m), m
        g = unreal.GameplayStatics.get_actor_of_class(ues.get_editor_world(), unreal.RDDungeonGenerator)
        if not g: P(f"no generator on {m}"); continue
        M = Map(g, J, A, tex, frames, template, fx); txt = M.all()
        if m in ("brokenspire", "bunkers"): assert not M.lacks, M.lacks
        if m == "bunkers":
            for n, it in M.made.items():
                for h, d in fits(it).items():
                    G = d.get_editor_property("gun34")
                    if G.get_editor_property("magazine") > 0: rows.append(dict(gun=n, hero=h, clip=[a.get_name() for a in d.get_editor_property("attacks")], damage=round(d.get_editor_property("damage"), 2), cycle=round(cycle_of(d), 3), play_rate=round(d.get_editor_property("play_rate"), 3), durability=d.get_editor_property("durability"),
                        club=[a.get_name() for a in G.get_editor_property("club_attacks")], club_damage=round(G.get_editor_property("club_damage"), 2)))
        if m == "bunkers":          # (the castle's start room gives an armour of each weight: a bunker's its own things)
            have = {str(i.name) for i in g.get_editor_property("items")}; assert set(J["start_room"]) <= have, sorted(set(J["start_room"]) - have); g.set_editor_property("start_room_items", [unreal.Name(n) for n in J["start_room"]])
        g.modify(); assert les.save_current_level(), m; lacks = M.lacks; M = g = None; P(f"loot {m}: {txt}" + (f"; NOT made: {', '.join(lacks)}" if lacks else ""))
    if rows: json.dump({"_note": "written by 988 loot: each gun's fit as the bunkers have it", "guns": rows}, open(os.path.join(L34, "guns34_measured.json"), "w", encoding="utf-8", newline="\n"), indent=1)
    left = sorted(names - set(tex)); P("pictures: " + (f"NOT DONE for {', '.join(left)}" if left else f"all {len(names)}"))

"""The game's numbers of the 138 kinds of animal (the list of 2026-12-28, PR 16; docs/improvements34_plan.md): from SourceArt/list34/dinos34.json (families, habits) and
dinos34_measured.json (what dino34.py built and measured) into SourceArt/list34/dinos34_game.json, which 987 dinos puts on brokenspire (pipeline/unreal/dinos34_ue.py).

    python dinos34_game.py            writes the json, prints each family's range beside list 32's thirteen, and how often each kind is drawn
    python dinos34_game.py check      the checks alone (nothing written)

The rule: a kind's hit points, blow, capsule, step, interval and turn are those of the nearest of list 32's thirteen (SourceArt/list32/dinos_game.json), scaled by its size
(length x width x height, both measured) with one exponent each, fitted to the thirteen among themselves; its blow also by its danger (dinos34.json's habits, 1 to 5). A
great kind stays under twice the Brachiosaurus's hit points. No draw of chance here: the same input, the same file."""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__)); SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt")); L34 = os.path.join(SA, "list34"); L32 = os.path.join(SA, "list32")
load = lambda *p: json.load(open(os.path.join(*p), encoding="utf-8"))

# each family's like among the thirteen, the danger that one stands for, its blow, its herd's round (m), the share of young, how often it goes down to drink
FAM = {"longnecks": ("Brachiosaurus", 3, "Blunt", 140, 0.34), "horned": ("Triceratops", 4, "Pierce", 110, 0.25), "plated": ("Stegosaurus", 3, "Pierce", 90, 0.25),
       "armoured": ("Ankylosaurus", 4, "Blunt", 70, 0.2), "duckbills": ("Parasaurolophus", 2, "Blunt", 150, 0.3), "boneheads": ("Gallimimus", 1, "Blunt", 110, 0.2),
       "birdmimics": ("Gallimimus", 1, "Slash", 200, 0.2), "eggthieves": ("Gallimimus", 1, "Slash", 110, 0.15), "scytheclaws": ("Allosaurus", 5, "Slash", 80, 0.2),
       "raptors": ("Velociraptor", 3, "Slash", 170, 0.0), "hunters": ("Allosaurus", 5, "Pierce", 210, 0.0), "sailbacks": ("Spinosaurus", 5, "Pierce", 90, 0.0),
       "runners": ("Velociraptor", 3, "Pierce", 120, 0.15), "flyers": ("Compsognathus", 1, "Pierce", 30, 0.0), "birds": ("Compsognathus", 1, "Pierce", 25, 0.0),
       "lizard": ("Compsognathus", 1, "Pierce", 14, 0.0), "dragonfly": ("Compsognathus", 1, "Pierce", 0, 0.0)}
# a kind that is not like its family's
LIKE = {"Ouranosaurus": ("Parasaurolophus", 2, "Blunt", 150, 0.3), "Deinocheirus": ("Spinosaurus", 5, "Slash", 90, 0.2), "Iguanodon": ("Parasaurolophus", 2, "Pierce", 150, 0.3),
        "Gigantoraptor": ("Allosaurus", 5, "Slash", 120, 0.15), "Quetzalcoatlus": ("Dilophosaurus", 4, "Pierce", 60, 0.0)}
TYRANTS = {"Albertosaurus", "Daspletosaurus", "Yutyrannus", "Tarbosaurus", "Alioramus"}
WARM = ["Cold", -0.2, "Fixed", "a beast of a warm age"]
GUARD = {"longnecks": [["Blunt", 0.3, "Fixed", "its size"], ["Slash", 0.2, "Fixed", "a hide a hand thick"]], "horned": [["Pierce", 0.25, "Fixed", "its frill and horns"]], "plated": [["Slash", 0.2, "Fixed", "its plates"]],
         "armoured": [["Slash", 0.35, "Fixed", "armour from nose to tail"], ["Pierce", 0.3, "Fixed", "armour from nose to tail"], ["Blunt", -0.15, "Fixed", "a blow rings through its plates"]],
         "boneheads": [["Blunt", 0.2, "Fixed", "a skull a hand thick"]]}
# who stands with whom (the user's pictures: long-necks and duckbills at the water with birds and flyers, runners among the ferns, a hunter near a herd). place: water (a shore within
# reach), woods (plants close), open, any; a part: its families, its chance, its share of its own herd's number, how far from the middle (m)
COMPANIES = [
    ("LongnecksAtTheWater", "water", 3.0, [(["longnecks"], 1, 1, 0), (["duckbills"], 0.8, 0.6, 45), (["flyers"], 0.6, 1, 0), (["birds"], 0.5, 0.8, 0)]),
    ("DuckbillsAtTheWater", "water", 2.4, [(["duckbills"], 1, 1, 0), (["horned", "armoured"], 0.45, 0.6, 50), (["birds"], 0.6, 0.8, 0), (["dragonfly"], 0.3, 1, 0)]),
    ("Fishers", "water", 1.6, [(["sailbacks", "raptors"], 1, 1, 0), (["flyers"], 0.6, 1, 0)]),
    ("Rookery", "water", 1.8, [(["flyers"], 1, 1, 0), (["birds"], 0.6, 1, 0), (["lizard"], 0.3, 1, 30)]),
    ("WaterBirds", "water", 1.8, [(["birds"], 1, 1, 0), (["dragonfly"], 0.8, 1, 0), (["lizard"], 0.4, 1, 30)]),
    ("Reeds", "water", 1.4, [(["dragonfly"], 1, 1, 0), (["lizard"], 0.6, 1, 25), (["runners", "eggthieves", "birdmimics"], 0.7, 0.7, 35)]),
    ("Drinkers", "water", 1.6, [(["horned", "plated", "armoured"], 1, 1, 0), (["longnecks"], 0.3, 0.6, 60), (["birds"], 0.4, 0.8, 0)]),
    ("SmallAtTheShore", "water", 1.3, [(["birdmimics", "eggthieves", "runners"], 1, 1, 0), (["birds"], 0.5, 1, 0)]),
    ("FernRunners", "woods", 3.0, [(["runners"], 1, 1, 0), (["lizard"], 0.35, 1, 18), (["eggthieves", "raptors"], 0.3, 0.7, 40)]),
    ("Boneheads", "woods", 1.3, [(["boneheads"], 1, 1, 0), (["runners"], 0.3, 0.7, 30)]),
    ("Scytheclaws", "woods", 1.3, [(["scytheclaws"], 1, 1, 0), (["runners"], 0.35, 0.7, 35)]),
    ("Grazers", "woods", 2.0, [(["plated", "armoured", "horned"], 1, 1, 0), (["runners"], 0.3, 0.7, 35)]),
    ("Browsers", "woods", 1.8, [(["duckbills", "longnecks"], 1, 1, 0), (["runners"], 0.4, 0.7, 40)]),
    ("WoodRaptors", "woods", 1.4, [(["raptors"], 1, 1, 0)]),
    ("WoodHunter", "woods", 2.2, [(["hunters", "sailbacks"], 1, 1, 0), (["duckbills", "plated"], 0.35, 0.6, 95)]),
    ("Longnecks", "open", 1.3, [(["longnecks"], 1, 1, 0), (["runners", "birdmimics"], 0.4, 0.7, 45), (["armoured"], 0.25, 0.7, 60)]),
    ("Threehorns", "open", 1.6, [(["horned"], 1, 1, 0), (["birdmimics"], 0.3, 0.7, 50), (["hunters"], 0.25, 1, 110)]),
    ("Plains", "open", 1.4, [(["plated", "armoured"], 1, 1, 0), (["eggthieves", "boneheads"], 0.35, 0.7, 40)]),
    ("OpenDuckbills", "open", 1.1, [(["duckbills", "sailbacks"], 1, 1, 0), (["raptors"], 0.25, 1, 100)]),
    ("Fast", "open", 1.3, [(["birdmimics", "eggthieves"], 1, 1, 0)]),
    ("Small", "open", 1.2, [(["runners", "boneheads", "lizard"], 1, 1, 0), (["scytheclaws"], 0.2, 1, 45)]),
    ("Hunter", "open", 2.4, [(["hunters", "sailbacks"], 1, 1, 0)]),
    ("Raptors", "open", 1.0, [(["raptors"], 1, 1, 0)]),
    ("Giants", "open", 0.7, [(["scytheclaws", "eggthieves"], 1, 1, 0), (["flyers"], 0.5, 1, 40)])]


def wide(v): return v["width_cm"] * (0.22 if v.get("family") == "flyers" else 1.0)          # (a flyer's width is its span: its wings are folded on the ground)


def vol(v): return v["length_cm"] * wide(v) * v["height_cm"] / 1e6


def clamp(x, a, b): return max(a, min(b, x))


def kind(k, v, h, R, E):
    f, n = k["family"], k["name"]; like, dref, blow, rnd, young = LIKE.get(n) or ((("Gallimimus", 1, "Blunt", 120, 0.15)) if f == "runners" and h.get("eats") != "hunts" else FAM[f]); r, e = R[like], E["Dino_" + like + "32"]; C = v["clips"]; q = vol(v) / vol(r); T = v["read_back"]["takes"]
    st = C.get("Walk", {}).get("stride_cm") or 20.0; hip = v.get("hip_cm") or v["height_cm"]; hunts = h.get("eats") == "hunts" or (f in ("sailbacks", "raptors") and h.get("eats") == "fishes"); small = v["length_cm"] <= 130
    radius = clamp(e["radius"] * ((v["length_cm"] * wide(v)) / (r["length_cm"] * r["width_cm"])) ** 0.5, 14, 280); hh = clamp(e["half_height"] * hip / r["hip_cm"], radius, 480)
    at = [a for a in ("Attack1", "Attack2", "Attack3") if a in C]; side = [-(C[a].get("reach_side_deg") or 0.0) for a in at]; fw = [abs(C[a].get("forward_cm") or C[a]["reach_cm"]) for a in at if abs(C[a].get("reach_side_deg") or 0.0) <= 30] or [v["length_cm"] * 0.4 * (1 if at else 0)]
    res = list(GUARD.get(f, []))
    if f in ("hunters", "sailbacks") and v["length_cm"] >= 1000 and hunts: res.append(["Slash", 0.15, "Fixed", "a thick hide"])
    if h.get("eats") == "fishes" and f in ("sailbacks", "birds"): res += [["Lightning", -0.25, "Fixed", "it lives in the water"], ["Fire", 0.15, "Fixed", "a wet hide"]]
    way = {"flyers": "flyer", "birds": "waterbird", "dragonfly": "dragonfly"}.get(f, "ground"); passive = not hunts and not (f in ("sailbacks",) and h["flees"] == 0 and h.get("eats") == "fishes")
    # (what its body gives: the thirteen's rows by the family's like)
    if f == "birds": loot = ["Raw Meat|0.5", "Feathers|0.7"]
    elif f in ("lizard",) or small: loot = ["Dinosaur Meat|0.2"]
    elif f == "flyers": loot = ["Dinosaur Meat|0.5"] + (["Thick Hide|0.8"] if n == "Quetzalcoatlus" else [])
    elif f in ("hunters", "sailbacks") and hunts: loot = ["Thick Hide|0.8", "Dinosaur Meat|0.8"] + (["Tyrant Tooth|0.5"] if n in TYRANTS and v["length_cm"] > 800 else ["Raptor Claw|0.5"])
    elif f == "raptors": loot = ["Raptor Claw|0.7", "Dinosaur Meat|0.4"]
    elif f == "longnecks": loot = ["Thick Hide|1", "Dinosaur Meat|1"]
    elif f == "horned": loot = ["Thick Hide|0.8", "Dinosaur Meat|0.8"] + (["Dinosaur Horn|0.6"] if v["length_cm"] > 250 else [])
    elif f in ("plated", "armoured"): loot = ["Thick Hide|0.9", "Dinosaur Meat|0.7"]
    elif f == "duckbills" or n == "Ouranosaurus": loot = ["Thick Hide|0.5", "Dinosaur Meat|0.9"]
    elif f == "scytheclaws" or n in ("Deinocheirus", "Gigantoraptor"): loot = ["Raptor Claw|0.5", "Dinosaur Meat|0.7"] + (["Thick Hide|0.6"] if v["length_cm"] > 400 else [])
    else: loot = ["Dinosaur Meat|0.6"]
    L = v["length_cm"] / 100.0; dmg = e["dmg"] * q ** 0.2 * (1 + 0.08 * (h["danger"] - dref)); e2 = {
        "name": f"Dino_{n}34", "model": n, "title": k.get("title", n), "family": f, "way": way, "fbx": v["fbx"], "textures": v["textures"]["A"], "seconds": {c: round((b - a) / 30.0, 4) for c, (a, b) in T.items()},
        "clips": {"idle": "Idle", "walk": "Walk" if "Walk" in C else None, "run": "Run" if "Run" in C else None, "attacks": at, "hit": "Hit" if "Hit" in C else None, "death": "Death" if "Death" in C else ("Fall" if "Fall" in C else None),
                  "roar": "Roar" if "Roar" in C else None, "rests": [c for c in ("Graze", "Call", "Look") if c in C], **{u: c for u, c in (("glide", "Glide"), ("flap", "Flap"), ("swim", "Swim"), ("flutter", "Flutter"), ("hover", "Hover"), ("fly", "Fly")) if c in C}},
        "walk": v.get("walk_cm_s") or 40.0, "run": v.get("run_cm_s"), "hits": {a: C[a]["hit_s"] for a in at}, "reach": round(max(60.0, max(fw) - radius), 1),
        "hp": round(clamp(e["hp"] * q ** 0.38, 0.2, 14.0), 2), "dmg": round(clamp(dmg, 0.25, 2.5), 2), "radius": round(radius, 1), "half_height": round(hh, 1), "sound": ("DinoKing" if v["length_cm"] >= 500 else "DinoSmall") if hunts else ("DinoGiant" if hip >= 70 else "DinoSmall"),
        "step": round(clamp(e["step"] * st / r["clips"]["Walk"]["stride_cm"], 18, 460)), "interval": round(clamp(e["interval"] * q ** 0.05, 1.2, 4.6), 2), "turn": round(clamp(e["turn"] * q ** -0.17, 26, 560)), "leash_m": e["leash_m"], "flees": bool(h["flees"]),
        "blow": blow, "resists": res + [WARM], "side": "hunters" if hunts else "herds", "foes": ["herds"] if hunts and not h["flees"] else [], "side_sight_m": 60, "body": [[b["bone"], b["radius"]] for b in v["body_spheres"]],
        "herd": {"n": [min(h["herd"][0], 8), min(h["herd"][1], 14)], "passive": passive, "hunter": hunts, "shakes": vol(v) >= 90, "young": young if passive and way == "ground" else 0.0, "young_scale": 0.45, "spread_m": round(clamp(2.5 + 1.15 * L, 3, 26), 1), "round_m": rnd, "drink": round(clamp(h["water"] * 0.8, 0, 0.9), 2), "loot": loot},
        "water": h["water"], "land": h["land"], "waterline": round(C.get("Swim", {}).get("waterline_cm") or 0.0, 1), "height": v["height_cm"], "length": v["length_cm"], "span": v["width_cm"] if f in ("flyers", "dragonfly") else 0.0,
        "tex_max": 512 if v["length_cm"] < 160 and f != "flyers" else 1024, "triangles": v["triangles"]}
    if any(abs(s) > 30 for s in side): e2["attack_yaws"] = [round(s, 1) for s in side]; e2["attack_arcs"] = [150.0 if abs(s) > 30 else 110.0 for s in side]
    return e2


def drawn(K):
    """how often each kind is laid by a company of each place (the game's own rule: WildDinos34's draw, RDList34g.cpp)"""
    S = {}
    for pl in ("water", "woods", "open"):
        cs = [c for c in COMPANIES if c[1] == pl]; tot = sum(c[2] for c in cs)
        for _, _, w, parts in cs:
            for fams, ch, _, _ in parts:
                fit = [(k, max(k["water"], 0.05) if pl == "water" else 1.0) for k in K if k["family"] in fams and (pl == "water" or k["land"] in (pl, "both") or k["family"] in ("lizard", "flyers"))]
                if pl == "water" and "raptors" in fams: fit = [(k, x) for k, x in fit if k["family"] != "raptors" or k["water"] >= 0.8]
                q = sum(x for _, x in fit); assert fit, ("a part no kind fits", pl, fams)
                for k, x in fit: S[k["model"]] = S.get(k["model"], 0) + w / tot * ch * x / q / 3
    return S


def main():
    D = load(L34, "dinos34.json"); M = load(L34, "dinos34_measured.json")["animals"]; R = load(L32, "dinos32.json")["animals"]; E = {e["name"]: e for e in load(L32, "dinos_game.json")["kinds"]}; K = []
    for k in D["kinds"] + D["others"]: K.append(kind(k, M[k["name"]], {**D["families"][k["family"]].get("habits", {}), **k.get("habits", {})}, R, E))
    assert len(K) == len(M) == len({k["name"] for k in K}) == 138, (len(K), len(M)); S = drawn(K); never = [k["model"] for k in K if S.get(k["model"], 0) <= 0]; assert not never, ("no company ever draws", never)
    for k in K:
        assert set(k["clips"]["attacks"]) <= set(k["seconds"]) and all(k["seconds"][a] > t for a, t in k["hits"].items()), k["name"]; assert k["half_height"] >= k["radius"], k["name"]; assert k["way"] == "dragonfly" or k["clips"]["walk"], k["name"]
        assert k["way"] != "flyer" or {"glide", "flap"} <= set(k["clips"]), k["name"]; assert not k["waterline"] or {"swim", "flutter"} <= set(k["clips"]), k["name"]
    print(f"{'family':12s} kinds  hp            dmg          radius       half_height  interval   turn      least drawn (a herd in how many)")
    for f in D["families"]:
        a = [k for k in K if k["family"] == f]; r = lambda x: f"{min(k[x] for k in a):g}-{max(k[x] for k in a):g}"; lo = min(a, key=lambda k: S[k["model"]]); print(f"{f:12s} {len(a):4d}  {r('hp'):13s} {r('dmg'):12s} {r('radius'):12s} {r('half_height'):12s} {r('interval'):10s} {r('turn'):9s} {lo['model']} 1/{1 / S[lo['model']]:.0f}")
    if "check" in sys.argv[1:]: return
    out = {"about": "Made by pipeline/blender_numpy/dinos34_game.py from dinos34.json and dinos34_measured.json: do not edit; 987 dinos puts it on brokenspire (docs/improvements34_plan.md, PR 16)",
           "grid": {"chance": 0.62, "reach_m": 260, "drop_m": 340}, "companies": [{"id": i, "place": p, "weight": w, "parts": [{"families": a, "chance": b, "share": c, "off_m": d} for a, b, c, d in q]} for i, p, w, q in COMPANIES], "kinds": K}
    p = os.path.join(L34, "dinos34_game.json")
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        f.write('{\n "about": %s,\n "grid": %s,\n "companies": [\n  %s\n ],\n "kinds": [\n  %s\n ]\n}\n' % (json.dumps(out["about"]), json.dumps(out["grid"]), ",\n  ".join(json.dumps(c) for c in out["companies"]), ",\n  ".join(json.dumps(k) for k in K)))
    json.load(open(p, encoding="utf-8")); print("written", p, os.path.getsize(p), "bytes")


if __name__ == "__main__": main()

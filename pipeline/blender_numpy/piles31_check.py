"""The clutter's settled piles judged without the editor (the list of 2026-12-24, PR 2): SourceArt/list26/piles26.json against its spec. A piece
is hung when it lies as high as it was dropped from (within 2 cm, its pile's middle moved on the plane only); each design's count, and
the settle's own ("hung", from 2026-12-24 on). Exit code 1 while any design has one.

    python piles31_check.py [<piles26.json> [<piles26_spec.json>]]"""
import json, os, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "claude_ue5", "SourceArt", "list26")
baked = json.load(open(sys.argv[1] if len(sys.argv) > 1 else os.path.join(R, "piles26.json"), encoding="utf-8"))["designs"]
spec = {d["id"]: d for d in json.load(open(sys.argv[2] if len(sys.argv) > 2 else os.path.join(R, "piles26_spec.json"), encoding="utf-8"))["designs"]}
bad = 0
for d in baked:
    drops = {}
    for p in spec[d["id"]]["pieces"]: drops.setdefault(p["piece"], []).append(p["at"][2])
    hung = [(p["piece"], round(p["loc"][2])) for p in d["pieces"] if p["loc"][2] > 8 and any(abs(p["loc"][2] - z) < 2.0 for z in drops.get(p["piece"], []))]
    short = len(spec[d["id"]]["pieces"]) - len(d["pieces"])
    if hung or d.get("hung") or short: print(d["id"], "hung", hung, "settle's own", d.get("hung"), "missing", short)
    bad += bool(hung or d.get("hung"))
print(f"{len(baked)} designs, {bad} with a hung piece"); sys.exit(1 if bad else 0)
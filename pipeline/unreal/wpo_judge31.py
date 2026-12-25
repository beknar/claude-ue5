"""Whether a material's world position offset bobs its plants, read off its graph (the list of 2026-12-24, PR 3; 983 plants, plants31.py). Pure
Python: it takes the material's and its functions' text as the editor exports them (.t3d), so it can be run on saved ones outside the editor:

    python wpo_judge31.py <material.t3d> [<function.t3d> ...]

The offset is followed back from the material's root as a sum of terms. Each term is the set of what it is made of:
    time    it changes with time (Time, a panner, the engine's SimpleGrassWind)
    hold    it is 0 at the plant's foot: weighted by the local position, or by the world position beside the object's (the height over the pivot)
    uv      weighted by a texture coordinate (the usual 1 - V up a card: taken as held, and said so)
    vc:R    weighted by the vertex colour's R (G, B, A; RGB any of them): held where the mesh's foot has none (vc~R: by 1 - R, where it is full)
    wp, op  the world's position, the object's; rvt a runtime virtual texture's sample (none is drawn in the wilds: it reads a constant); tex a
            texture's; fn:<name> a function whose graph was not given
A product has both sides' marks, a sum's terms stay apart, and so do a vector's components put together. A term with time and nothing that holds it
moves the whole plant up and down or about: the base bobs. A term with rvt or wp and neither time nor a hold stands it off its place: it shifts."""
import re, sys

NODE = re.compile(r"Begin Object Name=\"(MaterialExpression\w+)\" ExportPath=\"/Script/[\w.]+\.(MaterialExpression\w+)'")
REF = re.compile(r"Expression=\"?/Script/[\w.]+\.(\w+)'(?:[^']*:)?(\w+)'\"?")
OUT = re.compile(r"OutputIndex=(-?\d+)")
PROP = re.compile(r"^\s*(\w+)(?:\((\d+)\))?=(.*)$")
INNAME = re.compile(r"InputName=\"?([^\",)]*)\"?")
FN = re.compile(r"MaterialFunction=\"?/Script/Engine\.\w+'([^']+)'")
MAX_TERMS = 24
NO_HOLD = ("Sine", "Cosine", "Tangent", "Arcsine", "Arccosine", "Frac", "Floor", "Ceil", "Round", "OneMinus", "Noise", "VectorNoise", "TextureSample", "Sign", "Step")


def parse(text):
    """{"nodes": {name: {"cls", "in": {input: (node, output)}, "p": {property: text}, "fn", "out": [names]}}, "root": {input: (node, output)}}"""
    nodes, root, cur, depth = {}, {}, None, 0
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("Begin Object"):
            m = NODE.search(s)
            if m and " Class=" not in s: cur = nodes.setdefault(m.group(1), {"cls": m.group(2)[len("MaterialExpression"):], "in": {}, "p": {}, "fn": "", "out": []})
            elif "EditorOnlyData" in s and " Class=" not in s: cur = "root"
            else: cur = None
            continue
        if s.startswith("End Object"): cur = None; continue
        m = PROP.match(line)
        if not m or cur is None: continue
        key, idx, val = m.group(1), m.group(2), m.group(3)
        r = REF.search(val)
        if cur == "root":
            if r and key in ("WorldPositionOffset", "MaterialAttributes"):
                o = OUT.search(val); root[key] = (r.group(2), int(o.group(1)) if o else 0)
            continue
        if key == "MaterialFunction":
            f = FN.search(line); cur["fn"] = f.group(1).split(".")[0] if f else ""; continue
        if key in ("FunctionOutputs", "Outputs"):
            n = re.search(r"OutputName=\"?([^\",)]*)", val)
            if key == "FunctionOutputs" or not cur["fn"]: cur["out"].append(n.group(1) if n else "")
            continue
        if key == "Declaration":
            d = re.search(r"'(?:[^']*:)?(\w+)'", val)
            if d: cur["in"]["Declaration"] = (d.group(1), 0)
            continue
        if r and key not in ("Material", "Function"):
            nm = INNAME.search(val) if key in ("FunctionInputs", "Inputs") else None
            name = nm.group(1) if nm and nm.group(1) and nm.group(1) != "None" else (f"{key}({idx})" if idx else key)
            o = OUT.search(val); cur["in"][name] = (r.group(2), int(o.group(1)) if o else 0)
        cur["p"][f"{key}({idx})" if idx else key] = val
    return {"nodes": nodes, "root": root}


def trim(terms):
    out = []
    for t in terms:
        if t not in out: out.append(t)
    return out if len(out) <= MAX_TERMS else [frozenset().union(*out)]


def drop(flags, inverse=False):
    """what is left of a term's marks once its value at the foot is no longer its own (a sine of it, one minus it)"""
    out = set()
    for f in flags:
        if f == "hold": continue
        if f.startswith("vc:"): (out.add("vc~" + f[3:]) if inverse else None); continue
        if f.startswith("vc~"): (out.add("vc:" + f[3:]) if inverse else None); continue
        if f == "uv" and not inverse: continue
        out.add(f)
    return frozenset(out)


def pivot(flags):
    """the world's position beside the object's: the height over the pivot"""
    return frozenset((flags - {"wp", "op"}) | {"hold"}) if "wp" in flags and "op" in flags else flags


class Judge:
    def __init__(self, material, functions=None, switches=None):
        """material: parse()'s; functions: {path: parse()'s}; switches: {static switch parameter: bool} (an instance's), else each one's default"""
        self.m = material; self.fns = functions or {}; self.sw = switches or {}; self.asked = set(); self.notes = []

    # ---- the terms of an output
    def terms(self, g, ref, env, depth=0):
        if not ref or ref[0] not in g["nodes"] or depth > 220: return []
        key = (id(g), ref, id(env))
        if key in self.busy: return []
        if key in self.memo: return self.memo[key]
        self.busy.add(key)
        try: r = trim([pivot(t) for t in self._terms(g, ref, env, depth + 1)])
        finally: self.busy.discard(key)
        self.memo[key] = r
        return r

    def all_in(self, g, n, env, depth, skip=()):
        """every input's marks in one term"""
        fl = set()
        for k, r in n["in"].items():
            if k in skip: continue
            for t in self.terms(g, r, env, depth): fl |= t
        return frozenset(fl)

    def _terms(self, g, ref, env, d):
        n = g["nodes"][ref[0]]; c = n["cls"]; i = n["in"]; p = n["p"]
        T = lambda k: self.terms(g, i.get(k), env, d)
        const = lambda k: [] if float(re.sub(r"[^\d.eE+-]", "", p.get(k, "1") or "1") or 1) == 0.0 else [frozenset()]
        if c in ("Constant", "ScalarParameter"):
            v = p.get("R" if c == "Constant" else "DefaultValue", "0")
            # (a parameter may be set by an instance: never taken as 0)
            return [frozenset()] if c == "ScalarParameter" or float(v or 0) != 0.0 else []
        if c in ("Constant2Vector", "Constant3Vector", "Constant4Vector"):
            return [frozenset()] if any(float(x) != 0.0 for x in re.findall(r"[RGB]=(-?[\d.]+)", " ".join(f"{k}={v}" for k, v in p.items() if k in ("R", "G", "Constant")))) else []
        if c == "Time": return [frozenset({"time"})]
        if c == "Panner" or c == "Rotator": return [self.all_in(g, n, env, d) | {"time"}]
        if c in ("LocalPosition", "PreSkinnedPosition"): return [frozenset({"hold"})]
        if c == "WorldPosition": return [frozenset({"wp"})]
        if c in ("ObjectPositionWS", "ActorPositionWS"): return [frozenset({"op"})]
        if c == "VertexColor": return [frozenset({"vc:" + {1: "R", 2: "G", 3: "B", 4: "A"}.get(ref[1], "RGB")})]
        if c == "TextureCoordinate": return [frozenset({"uv"})]
        if c.startswith("RuntimeVirtualTextureSample"): return [frozenset({"rvt"})]
        if c.startswith("TextureSample"): return [drop(self.all_in(g, n, env, d)) - {"wp"} | {"tex"}]
        if c == "Reroute": return T("Input")
        if c == "NamedRerouteUsage": return T("Declaration")
        if c == "NamedRerouteDeclaration": return T("Input")
        if c in ("ComponentMask", "Normalize", "Abs", "Transform", "TransformPosition", "Saturate", "SquareRoot", "Truncate", "DDX", "DDY", "VertexInterpolator"):
            return [t for k in i for t in T(k)]
        if c == "OneMinus": return [drop(t, True) for t in (T("Input") or [frozenset()])]
        if c in ("Sine", "Cosine", "Frac", "Noise", "VectorNoise", "Floor", "Ceil", "Round", "Tangent", "Sign"):
            return [drop(self.all_in(g, n, env, d))]
        if c in ("Add", "Subtract"):
            a = T("A") if "A" in i else const("ConstA"); b = T("B") if "B" in i else const("ConstB")
            if c == "Subtract" and any("wp" in t for t in a) and any("op" in t for t in b): return [frozenset().union(*a, *b)]
            if c == "Subtract" and any("op" in t for t in a) and any("wp" in t for t in b): return [frozenset().union(*a, *b)]
            return a + b
        if c == "Multiply":
            a = T("A") if "A" in i else const("ConstA"); b = T("B") if "B" in i else const("ConstB")
            return [x | y for x in a for y in b]
        if c == "Divide":
            a = T("A") if "A" in i else const("ConstA"); b = frozenset().union(*(T("B") or [frozenset()]))
            return [x | drop(b) for x in a]
        if c == "Power": return [x | drop(frozenset().union(*(T("Exponent") or [frozenset()]))) for x in T("Base")]
        if c == "LinearInterpolate":
            a = T("A") if "A" in i else const("ConstA"); b = T("B") if "B" in i else const("ConstB")
            al = T("Alpha") or [frozenset()]
            return [x | drop(y, True) for x in a for y in al] + [x | y for x in b for y in al]
        if c in ("Clamp", "Min", "Max"):
            return [frozenset().union(*(t for k in i for t in T(k)))] if i else [frozenset()]
        if c in ("Distance",): return [frozenset().union(*(t for k in i for t in T(k)))]
        if c in ("AppendVector",): return T("A") + T("B")
        if c in ("StaticSwitchParameter", "StaticSwitch", "StaticSwitchParameter2"):
            nm = re.sub(r'"', "", p.get("ParameterName", "")); on = self.sw.get(nm)
            if on is None and c != "StaticSwitch": on = p.get("DefaultValue", "False").startswith("True")
            if on is None: return T("A") + T("B")
            return T("A") if on else T("B")
        if c in ("FeatureLevelSwitch", "QualitySwitch", "ShadingPathSwitch", "ShaderStageSwitch", "VirtualTextureFeatureSwitch", "NaniteReplace", "NanitePassSwitch", "If", "Switch"):
            return [t for k in i for t in T(k)]
        if c == "FunctionInput":
            nm = re.sub(r'"', "", p.get("InputName", ""))
            if env and nm in env["in"]: return self.terms(env["g"], env["in"][nm], env["env"], d)
            return T("Preview") or [frozenset()]
        if c == "FunctionOutput": return T("A")
        if c == "MaterialFunctionCall": return self.call(g, n, ref, env, d)
        if c == "GetMaterialAttributes":
            return self.attributes(g, i.get("MaterialAttributes"), env, d)          # (its outputs are the attributes': the offset taken)
        fl = self.all_in(g, n, env, d)
        if c == "Custom" and re.search(r"\bGameTime\b|\bRealTime\b", p.get("Code", "")): fl |= {"time"}
        return [fl]

    def call(self, g, n, ref, env, d):
        name = n["fn"].rsplit("/", 1)[-1]; i = n["in"]
        T = lambda k: self.terms(g, i.get(k), env, d)
        if name == "SimpleGrassWind":
            # (the engine's: a rotation about an axis by the time, times the intensity and the weight, and the additional offset added)
            w = T("WindWeight") if "WindWeight" in i else [frozenset()]
            return [x | y | {"time"} for x in (T("WindIntensity") or [frozenset()]) for y in w] + T("AdditionalWPO")
        if name in ("ObjectPivotPoint", "ActorPositionWS"): return [frozenset({"op"})]
        if name.startswith("MakeFloat") or name.startswith("Append"): return [t for k in i for t in T(k)]
        f = self.fns.get(n["fn"])
        if f is None:
            self.asked.add(n["fn"])
            return [self.all_in(g, n, env, d) | {"fn:" + name} | ({"time"} if "wind" in name.lower() or "sway" in name.lower() else set())]
        outs = [x for x, y in f["nodes"].items() if y["cls"] == "FunctionOutput"]
        want = n["out"][ref[1]] if 0 <= ref[1] < len(n["out"]) else None
        o = next((x for x in outs if re.sub(r'"', "", f["nodes"][x]["p"].get("OutputName", "Result")) == want), None) or (outs[0] if outs else None)
        if o is None: return [self.all_in(g, n, env, d) | {"fn:" + name}]
        e2 = {"g": g, "in": i, "env": env}; self.envs.append(e2)          # (kept: the memo knows an environment by its id)
        return self.terms(f, (o, 0), e2, d)

    # ---- the offset of a chain of material attributes
    def attributes(self, g, ref, env, d=0):
        if not ref or ref[0] not in g["nodes"] or d > 220: return []
        n = g["nodes"][ref[0]]; c = n["cls"]; i = n["in"]
        W = next((k for k in i if k.replace(" ", "").lower() == "worldpositionoffset"), None)
        if W: return self.terms(g, i[W], env, d + 1)
        if c == "MakeMaterialAttributes": return []
        if c == "SetMaterialAttributes": return self.attributes(g, i.get("MaterialAttributes") or i.get("Inputs(0)"), env, d + 1)
        if c == "FunctionInput":
            nm = re.sub(r'"', "", n["p"].get("InputName", ""))
            return self.attributes(env["g"], env["in"][nm], env["env"], d + 1) if env and nm in env["in"] else []
        if c == "MaterialFunctionCall":
            f = self.fns.get(n["fn"])
            if f is None: self.asked.add(n["fn"]); self.notes.append("attributes through " + n["fn"]); return [t for k in i for t in self.attributes(g, i[k], env, d + 1)]
            outs = [x for x, y in f["nodes"].items() if y["cls"] == "FunctionOutput"]
            want = n["out"][ref[1]] if 0 <= ref[1] < len(n["out"]) else None
            o = next((x for x in outs if re.sub(r'"', "", f["nodes"][x]["p"].get("OutputName", "Result")) == want), None) or (outs[0] if outs else None)
            e2 = {"g": g, "in": i, "env": env}; self.envs.append(e2)
            return self.attributes(f, f["nodes"][o]["in"].get("A"), e2, d + 1) if o else []
        if c in ("StaticSwitchParameter", "StaticSwitch"):
            nm = re.sub(r'"', "", n["p"].get("ParameterName", "")); on = self.sw.get(nm)
            if on is None and c == "StaticSwitchParameter": on = n["p"].get("DefaultValue", "False").startswith("True")
            if on is not None: return self.attributes(g, i.get("A" if on else "B"), env, d + 1)
        return [t for k in i for t in self.attributes(g, i[k], env, d + 1)]

    def run(self):
        self.memo, self.busy, self.envs = {}, set(), []
        r = self.m["root"]
        if "MaterialAttributes" in r: ts = self.attributes(self.m, r["MaterialAttributes"], None)
        else: ts = self.terms(self.m, r.get("WorldPositionOffset"), None)
        return trim(ts)


def held(term, foot=None):
    """whether a term is 0 at the foot; foot: the mesh's foot's mean vertex colour {"R", "G", "B", "A"} (none known: a colour is taken to hold)"""
    if "hold" in term or "uv" in term: return True
    for f in term:
        if not f.startswith("vc"): continue
        ch = f[3:]; full = f[2] == "~"
        if foot is None: return True
        v = max(foot[c] for c in ch)
        if (v >= 0.8) if full else (v <= 0.2): return True
    return False


def verdict(terms, foot=None):
    """"still", "bobs", "shifts" (off its foot without moving), "held" """
    loose = [t for t in terms if not held(t, foot)]
    if any("time" in t for t in loose): return "bobs"
    if any("rvt" in t or "wp" in t for t in loose): return "shifts"
    return "held" if any("time" in t for t in terms) else "still"


def say(terms): return ["+".join(sorted(t)) or "constant" for t in terms]


if __name__ == "__main__":
    def rd(p):
        b = open(p, "rb").read()
        return b.decode("utf-16") if b[:2] in (b"\xff\xfe", b"\xfe\xff") else b.decode("utf-8", "replace")
    fns = {}
    for p in sys.argv[2:]:
        t = rd(p); m = re.search(r"ExportPath=\"/Script/Engine\.MaterialFunction'([^']+)'", t)
        fns[m.group(1).split(".")[0]] = parse(t)
    j = Judge(parse(rd(sys.argv[1])), fns); ts = j.run()
    print(sys.argv[1], "->", verdict(ts), "| foot without colour:", verdict(ts, {"R": 1, "G": 1, "B": 1, "A": 1}), "|", say(ts), "| functions not given:", sorted(j.asked), j.notes)

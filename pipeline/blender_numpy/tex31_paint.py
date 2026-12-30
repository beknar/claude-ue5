"""tex31_paint.py: the textures of the list of 2026-12-24's new pieces (docs/improvements31_plan.md: Vel Morrath's white marble and gold,
Ashenreach's riveted iron and copper, Graymourne's clay tiles and timber, Kethrys's dark stone, verdigris and runes, the lava's crust),
painted on the LAN image server (InvokeAI, FLUX) and made into maps that tile.

    python tex31_paint.py paint <textures31.json> <out_dir> [--only id,id] [--seeds N]
        queues each texture's picture (seeds from its id: a run paints the same pictures again), downloads them to
        <out_dir>/raw/<id>_<k>.png with a line each in <out_dir>/raw/manifest.json; one already downloaded is not asked for again
    python tex31_paint.py sheet <textures31.json> <out_dir>
        contact sheets <out_dir>/sheets/<set>.png, to be looked at one by one (no maker's mark, no writing, laid flat); the choice is
        written in the json by hand: "pick" (default 0)
    python tex31_paint.py maps <textures31.json> <out_dir> [--only id,id]
        <out_dir>/maps/T31_<id>_D/_N/_ORM[/_E].png from the picked picture. A "tile" texture is cut at its own period (the window whose
        far edges match its near ones best) and its edges blended over a narrow band, so bricks and rivets meet; "u" tiles across only;
        "none" is kept whole (a banner, a window). Colour levelled to "luma", the normal from the picture's detail ("bump"), roughness
        ("rough" +/- by the detail), metal ("metal", or "gold": only its yellow parts), glow ("glow": its bright warm or bright blue
        parts). Prints each map's seam: the step across the wrap over the picture's own mean step (1 is no seam)
    python tex31_paint.py smoke <textures31.json> <out_dir>
        <out_dir>/maps/T31_smoke_D.png: billows that tile, for the plumes (made by number, not painted)
    paint: standard library only; sheet and maps: Pillow and numpy.
out_dir: claude_ue5/SourceArt/list31/art31 (ignored: images are never committed)."""
import json, os, sys, time, urllib.parse, urllib.request, zlib

args = sys.argv[1:]


def opt(name, default=None):
    if name in args:
        i = args.index(name); v = args[i + 1]; del args[i:i + 2]; return v
    return default


ONLY = opt("--only"); SEEDS = opt("--seeds")
if len(args) < 3: raise SystemExit(__doc__)
CMD, DATA, OUT = args[:3]
D = json.load(open(DATA, encoding="utf-8"))
RAW = os.path.join(OUT, "raw")
TEX = [t for t in D["textures"] if not ONLY or t["id"] in ONLY.split(",")]


def smoke_map():
    """billows: folded noise in five octaves, each a random lattice that wraps, smoothly read; 512 square, grey"""
    import numpy as np
    from PIL import Image
    n = 512; r = np.random.default_rng(31); a = np.zeros((n, n)); w = 0.0
    for o in range(5):
        c = 4 << o; g = r.random((c, c)); x = np.arange(n) * c / n; i = x.astype(int); f = x - i; f = f * f * (3 - 2 * f); j = (i + 1) % c
        top = g[np.ix_(i, i)] * (1 - f) + g[np.ix_(i, j)] * f; bot = g[np.ix_(j, i)] * (1 - f) + g[np.ix_(j, j)] * f
        v = top * (1 - f)[:, None] + bot * f[:, None]; a += np.abs(2 * v - 1) * 0.55 ** o; w += 0.55 ** o
    a /= w; lo, hi = np.percentile(a, (2, 98)); a = np.clip((a - lo) / (hi - lo), 0, 1); os.makedirs(os.path.join(OUT, "maps"), exist_ok=True)
    Image.fromarray((a * 255).astype("uint8")).convert("RGB").save(os.path.join(OUT, "maps", "T31_smoke_D.png")); print("TEX31 smoke", round(float(a.mean()), 3))


if CMD == "smoke": smoke_map(); raise SystemExit(0)


def prompt_of(t): return f"{D['style'][t.get('style', 'tile')]}, {t['prompt']}"
def size_of(t): return t.get("size", [1024, 1024])
def seeds_of(t, n): return [(zlib.crc32(t["id"].encode()) + k * 7919) % 2 ** 31 for k in range(n)]


def paint():
    inv = D["invoke"]; host = inv["host"].rstrip("/"); n = int(SEEDS or inv["seeds"]); os.makedirs(RAW, exist_ok=True)

    def call(path, body=None, method=None):
        req = urllib.request.Request(host + path, method=method or ("POST" if body is not None else "GET")); data = None
        if body is not None: data = json.dumps(body).encode(); req.add_header("Content-Type", "application/json")
        with urllib.request.urlopen(req, data, timeout=120) as r: raw = r.read()
        return json.loads(raw) if raw[:1] in (b"{", b"[") else raw

    def ref(kind, name):
        for m in call("/api/v2/models/?model_type=" + kind)["models"]:
            if m["name"] == name: return {k: m[k] for k in ("key", "hash", "name", "base", "type")}
        raise SystemExit(f"no {kind} model named {name!r} on {host}")
    board = next((b["board_id"] for b in call("/api/v1/boards/?all=true") if b["board_name"] == inv["board"]), None) \
        or call("/api/v1/boards/?board_name=" + urllib.parse.quote(inv["board"]), method="POST")["board_id"]
    loader = {"id": "loader", "type": "flux_model_loader", "is_intermediate": True, "use_cache": True, "model": ref("main", inv["model"]),
              "t5_encoder_model": ref("t5_encoder", inv["t5_encoder"]), "clip_embed_model": ref("clip_embed", inv["clip_embed"]), "vae_model": ref("vae", inv["vae"])}
    edges = [(("loader", "transformer"), ("denoise", "transformer")), (("loader", "clip"), ("pos", "clip")), (("loader", "t5_encoder"), ("pos", "t5_encoder")),
             (("loader", "max_seq_len"), ("pos", "t5_max_seq_len")), (("pos", "conditioning"), ("denoise", "positive_text_conditioning")),
             (("denoise", "latents"), ("out", "latents")), (("loader", "vae"), ("out", "vae"))]
    man = os.path.join(RAW, "manifest.json"); M = json.load(open(man)) if os.path.exists(man) else []
    have = {(m["id"], m["seed"]) for m in M if os.path.exists(os.path.join(RAW, m["file"]))}; pending = {}
    for t in TEX:
        seeds = [s for s in seeds_of(t, n) if (t["id"], s) not in have]
        if not seeds: continue
        w, h = size_of(t)
        g = {"id": "tex31", "nodes": {"loader": loader,
             "pos": {"id": "pos", "type": "flux_text_encoder", "is_intermediate": True, "use_cache": True, "prompt": prompt_of(t)},
             "denoise": {"id": "denoise", "type": "flux_denoise", "is_intermediate": True, "use_cache": True, "denoising_start": 0.0, "denoising_end": 1.0,
                         "add_noise": True, "cfg_scale": 1.0, "cfg_scale_start_step": 0, "cfg_scale_end_step": -1, "width": w, "height": h,
                         "num_steps": inv["steps"], "guidance": inv["guidance"], "seed": 0},
             "out": {"id": "out", "type": "flux_vae_decode", "is_intermediate": False, "use_cache": False, "board": {"board_id": board}}},
             "edges": [{"source": {"node_id": a, "field": b}, "destination": {"node_id": c, "field": d}} for (a, b), (c, d) in edges]}
        r = call("/api/v1/queue/default/enqueue_batch", {"prepend": False, "batch": {"graph": g, "runs": 1, "origin": "claude-ue5", "destination": "tex31",
                 "data": [[{"node_path": "denoise", "field_name": "seed", "items": seeds}]]}})
        for i in r["item_ids"]: pending[i] = t
    print("queued", len(pending), flush=True); t0 = time.time()
    while pending:
        time.sleep(4)
        for i in list(pending):
            it = call(f"/api/v1/queue/default/i/{i}")
            if it["status"] in ("pending", "in_progress"): continue
            t = pending.pop(i); seed = next(f["value"] for f in it["field_values"] if f["field_name"] == "seed")
            if it["status"] != "completed": print("FAILED", t["id"], it["status"], it.get("error_message"), flush=True); continue
            img = next(v["image"]["image_name"] for v in it["session"]["results"].values() if "image" in v)
            k = seeds_of(t, 16).index(seed); f = f"{t['id']}_{k}.png"
            open(os.path.join(RAW, f), "wb").write(call(f"/api/v1/images/i/{img}/full"))
            M = [m for m in M if (m["id"], m["seed"]) != (t["id"], seed)] + [dict(id=t["id"], seed=seed, index=k, file=f, prompt=prompt_of(t))]
            json.dump(M, open(man, "w"), indent=1); print(f"done {f} ({len(pending)} left, {time.time() - t0:.0f}s)", flush=True)
    print("paint done")


def sheet():
    from PIL import Image, ImageDraw
    os.makedirs(os.path.join(OUT, "sheets"), exist_ok=True)
    for s in sorted({t["set"] for t in TEX}):
        fs = [(t, k, os.path.join(RAW, f"{t['id']}_{k}.png")) for t in TEX if t["set"] == s for k in range(16)]
        fs = [f for f in fs if os.path.exists(f[2])]
        if not fs: continue
        c = 340; cols = 6; S = Image.new("RGB", (c * cols, (c + 24) * ((len(fs) + cols - 1) // cols)), (30, 30, 30)); dr = ImageDraw.Draw(S)
        for i, (t, k, f) in enumerate(fs):
            im = Image.open(f).convert("RGB"); im.thumbnail((c - 6, c - 6)); x, y = i % cols * c, i // cols * (c + 24)
            S.paste(im, (x + 3, y + 3)); dr.text((x + 6, y + c + 2), f"{t['id']} #{k}{' PICK' if t.get('pick', 0) == k else ''}", fill=(255, 255, 255))
        p = os.path.join(OUT, "sheets", f"{s}.png"); S.save(p); print("sheet", p, len(fs))


def maps():
    import numpy as np
    from PIL import Image
    os.makedirs(os.path.join(OUT, "maps"), exist_ok=True)

    def period(a, ax):
        """the window of one period along ax, its first band blended with what follows its end"""
        a = np.moveaxis(a, ax, 0); n = a.shape[0]; b = max(8, n // 24); g = a.mean(axis=2)[:, ::4]; best = None
        for P in range(int(n * 0.6), n - b, 4):
            for x0 in range(0, n - b - P + 1, 8):
                e = float(np.abs(g[x0:x0 + b] - g[x0 + P:x0 + P + b]).mean()) * (1.0 + 0.15 * (1.0 - P / n))
                if best is None or e < best[0]: best = (e, x0, P)
        _, x0, P = best; out = a[x0:x0 + P].copy(); w = (np.arange(b) + 0.5)[:, None, None] / b
        out[:b] = a[x0 + P:x0 + P + b] * (1 - w) + a[x0:x0 + b] * w
        return np.moveaxis(out, 0, ax)

    def blur(g, r):
        k = np.exp(-0.5 * (np.arange(-3 * r, 3 * r + 1) / r) ** 2); k /= k.sum()
        for ax in (0, 1):
            p = [(0, 0), (0, 0)]; p[ax] = (3 * r, 3 * r)
            g = np.apply_along_axis(lambda v: np.convolve(v, k, "valid"), ax, np.pad(g, p, mode="wrap"))
        return g
    save = lambda a, p: Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)).save(p)
    for t in TEX:
        src = os.path.join(RAW, f"{t['id']}_{t.get('pick', 0)}.png")
        if not os.path.exists(src): print("no picture:", t["id"]); continue
        a = np.asarray(Image.open(src).convert("RGB"), np.float32) / 255; mode = t.get("tiles", "tile"); w, h = t.get("out", [1024, 1024])
        if t.get("crop"): x0, y0, x1, y1 = t["crop"]; a = a[int(y0 * a.shape[0]):int(y1 * a.shape[0]), int(x0 * a.shape[1]):int(x1 * a.shape[1])]
        if mode in ("tile", "u"): a = period(a, 1)
        if mode == "tile": a = period(a, 0)
        a = np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).resize((w, h), Image.LANCZOS), np.float32) / 255
        g = a @ np.array([0.299, 0.587, 0.114], np.float32)
        if mode == "tile":                                      # (large blotches of light taken out: they read as a repeat across a wall)
            f = t.get("flatten", 0.7); low = blur(g, max(8, w // 8)); a = a * (1 - f + f * float(g.mean()) / np.maximum(low, 0.02))[..., None]; g = a @ np.array([0.299, 0.587, 0.114], np.float32)
        if t.get("tint"):          # (its own shades of a colour given: "tint" [r, g, b] sRGB, "tint_share")
            c_ = np.array(t["tint"], np.float32); sh = t.get("tint_share", 1.0); a = a * (1 - sh) + sh * g[..., None] * c_ / max(1e-3, float(c_ @ np.array([0.299, 0.587, 0.114], np.float32))); g = a @ np.array([0.299, 0.587, 0.114], np.float32)
        if t.get("contrast"): m_ = a.mean((0, 1)); a = np.clip(m_ + (a - m_) * t["contrast"], 0, 1); g = a @ np.array([0.299, 0.587, 0.114], np.float32)          # (the list of 2026-12-28, PR 15: a velvet out of bristles)
        if t.get("luma"): a = a * (t["luma"] / max(1e-3, float(g.mean()))); g = np.clip(g * (t["luma"] / max(1e-3, float(g.mean()))), 0, 1)
        d = blur(g, 1) - blur(g, 24); d = d / max(1e-3, float(np.abs(d).mean()) * 4)
        s = t.get("bump", 1.0) * w / 1024 * 1.6; nx = -(np.roll(d, -1, 1) - np.roll(d, 1, 1)) * s; ny = (np.roll(d, -1, 0) - np.roll(d, 1, 0)) * s
        l = np.sqrt(nx * nx + ny * ny + 1); N = np.stack([nx / l, ny / l, 1 / l], 2) * 0.5 + 0.5      # (OpenGL's green, as glTF; the stage flips it for Unreal)
        yellow = np.clip((a[..., 0] - a[..., 2]) * 3.2 - 0.35, 0, 1) * np.clip((a[..., 1] - a[..., 2]) * 5 - 0.3, 0, 1)
        metal = yellow if t.get("metal") == "gold" else np.full_like(g, float(t.get("metal", 0)))
        rough = np.clip(t.get("rough", 0.75) - 0.12 * d - (0.45 * metal if t.get("metal") == "gold" else 0), 0.08, 1)
        out = os.path.join(OUT, "maps", f"T31_{t['id']}_"); save(a, out + "D.png"); save(N, out + "N.png")
        save(np.stack([np.clip(1 + 0.35 * np.minimum(d, 0), 0, 1), rough, metal], 2), out + "ORM.png")
        if t.get("glow"):
            r, gg, b = a[..., 0], a[..., 1], a[..., 2]
            m = np.clip((r - b) * 2.4 - 0.5, 0, 1) * np.clip(r * 2.4 - 0.9, 0, 1) if t["glow"] == "warm" else np.clip((np.maximum(b, gg) - r) * 3 - 0.35, 0, 1) * np.clip(np.maximum(b, gg) * 2.2 - 0.7, 0, 1)
            save(a * m[..., None], out + "E.png")
        step = lambda ax: float(np.abs(np.diff(g, axis=ax)).mean()); wrap = [abs(g[:, 0] - g[:, -1]).mean() / step(1), abs(g[0] - g[-1]).mean() / step(0)]
        print(f"{t['id']}: seam {wrap[0]:.1f} across, {wrap[1]:.1f} down; luma {float(g.mean()):.2f}; metal {float(metal.mean()):.2f}", flush=True)


{"paint": paint, "sheet": sheet, "maps": maps}[CMD]()

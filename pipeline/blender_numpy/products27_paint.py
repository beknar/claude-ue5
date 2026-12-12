"""products27_paint.py: Heaven's shop goods' labels (the list of 2026-12-11, PR 6: docs/improvements27_plan.md, "the shops' products with
labels and pictures"), painted on the LAN image server and put together into one atlas a shop kind.

    python products27_paint.py paint <products27.json> <out_dir> [--only id,id] [--seeds N]
        queues each product's label on InvokeAI (FLUX, the server's own flux_model_loader -> flux_text_encoder -> flux_denoise ->
        flux_vae_decode graph, as rdm4_ui_gen.py) at its face's shape, `seeds` pictures a product (seeds from its id: a run paints the same
        pictures again), downloads them to <out_dir>/raw/<id>_<seed index>.png with a line each in <out_dir>/raw/manifest.json. A picture
        already downloaded is not asked for again. Standard library only.
    python products27_paint.py sheet <products27.json> <out_dir>
        contact sheets <out_dir>/sheets/sheet_<kind>.png: every picture of a kind with its id and seed index under it, to be looked at one
        by one (no real maker's name or mark: the rule of 2026-11-22, heaven.md; a picture that is no flat label). The choice is written
        in the json by hand: "pick" (the seed index taken), "reject" (indices refused). Needs Pillow.
    python products27_paint.py atlas <products27.json> <out_dir>
        each kind's atlas <out_dir>/T_HV_Prod27_<kind name>.png (atlas.px square, atlas.grid cells a side, a product a cell by its order
        within its kind): its label (the picked picture, cropped to the label where the picture left a plain margin round it) over the
        cell's top label_share, then a strip of its body colour and a strip of its cap colour (products27_meshes.py's UVs read the same
        numbers), each edge padded by repeating its last pixels. Needs Pillow and numpy.

The pictures are made-up products (made-up names, pictures of their contents, a price sticker); FLUX ignores negative words, so the
prompts say only what is there. out_dir: claude_ue5/SourceArt/list27/products27_art (ignored: images are never committed)."""
import json, os, sys, time, zlib, urllib.request, urllib.parse

args = sys.argv[1:]


def opt(name, default=None):
    if name in args:
        i = args.index(name); v = args[i + 1]; del args[i:i + 2]; return v
    return default


ONLY = opt("--only"); SEEDS = opt("--seeds")
CMD, DATA, OUT = args[0], args[1], args[2]
D = json.load(open(DATA, encoding="utf-8"))
RAW = os.path.join(OUT, "raw")
PRODUCTS = [p for p in D["products"] if not ONLY or p["id"] in ONLY.split(",")]


def face_aspect(p):
    """the label's width over its height as it lies on the mesh: a box's front; a can's or bottle's visible half round its label band"""
    if p["shape"] == "box": return p["w"] / p["h"]
    import math
    band = p["h"] * (0.46 if p["shape"] == "bottle" else 0.88)          # (products27_meshes.py's label bands)
    return math.pi * p["w"] / 2.0 / band


def size_for(p):
    """FLUX's picture size: about a megapixel at the label's shape, multiples of 64, 512 to 1536 a side"""
    a = max(0.33, min(3.0, face_aspect(p)))
    w = int(round((a * 1048576) ** 0.5 / 64.0)) * 64; h = int(round((1048576 / a) ** 0.5 / 64.0)) * 64
    return max(512, min(1536, w)), max(512, min(1536, h))


def prompt_of(p):
    """the product's words with its container's name taken out before "label" (with "tin", "jar" or "bottle" in it FLUX painted the whole
    tin or bottle standing on a backdrop (the first run's sheets), not its label laid flat)"""
    import re
    what = re.sub(r"\b(spray can|tablet bottle|capsule bottle|bottled|bottle|tin|jar|can)\s+(?=label)", "", p["prompt"])
    return (f"{D['style'][p['shape']]}, {what}, the made-up brand name \"{p['brand']}\" printed large in bold letters at the top and "
            f"the words \"{p['label']}\" under it, {D['sticker']}")


def seeds_of(p, n):
    return [(zlib.crc32(p["id"].encode()) + k * 7919) % 2 ** 31 for k in range(n)]


# ------------------------------------------------------------------------------------------------ paint
def paint():
    INV = D["invoke"]; HOST = INV["host"].rstrip("/")
    n_seeds = int(SEEDS or INV["seeds"])
    os.makedirs(RAW, exist_ok=True)

    def call(path, body=None, method=None):
        req = urllib.request.Request(HOST + path, method=method or ("POST" if body is not None else "GET"))
        data = None
        if body is not None:
            data = json.dumps(body).encode(); req.add_header("Content-Type", "application/json")
        with urllib.request.urlopen(req, data, timeout=120) as r:
            raw = r.read()
        return json.loads(raw) if raw[:1] in (b"{", b"[") else raw

    def model_ref(model_type, name):
        for m in call("/api/v2/models/?model_type=" + model_type)["models"]:
            if m["name"] == name: return {k: m[k] for k in ("key", "hash", "name", "base", "type")}
        raise SystemExit(f"no {model_type} model named {name!r} on {HOST}")

    def board_id(name):
        for b in call("/api/v1/boards/?all=true"):
            if b["board_name"] == name: return b["board_id"]
        return call("/api/v1/boards/?board_name=" + urllib.parse.quote(name), method="POST")["board_id"]

    loader = {"id": "loader", "type": "flux_model_loader", "is_intermediate": True, "use_cache": True,
              "model": model_ref("main", INV["model"]), "t5_encoder_model": model_ref("t5_encoder", INV["t5_encoder"]),
              "clip_embed_model": model_ref("clip_embed", INV["clip_embed"]), "vae_model": model_ref("vae", INV["vae"])}
    board = board_id(INV["board"])
    edges = [(("loader", "transformer"), ("denoise", "transformer")), (("loader", "clip"), ("pos", "clip")),
             (("loader", "t5_encoder"), ("pos", "t5_encoder")), (("loader", "max_seq_len"), ("pos", "t5_max_seq_len")),
             (("pos", "conditioning"), ("denoise", "positive_text_conditioning")),
             (("denoise", "latents"), ("out", "latents")), (("loader", "vae"), ("out", "vae"))]

    def graph(prompt, w, h):
        return {"id": "products27", "nodes": {
            "loader": loader,
            "pos": {"id": "pos", "type": "flux_text_encoder", "is_intermediate": True, "use_cache": True, "prompt": prompt},
            "denoise": {"id": "denoise", "type": "flux_denoise", "is_intermediate": True, "use_cache": True,
                        "denoising_start": 0.0, "denoising_end": 1.0, "add_noise": True, "cfg_scale": 1.0,
                        "cfg_scale_start_step": 0, "cfg_scale_end_step": -1, "width": w, "height": h,
                        "num_steps": INV["steps"], "guidance": INV["guidance"], "seed": 0},
            "out": {"id": "out", "type": "flux_vae_decode", "is_intermediate": False, "use_cache": False, "board": {"board_id": board}}},
            "edges": [{"source": {"node_id": a, "field": b}, "destination": {"node_id": c, "field": d}} for (a, b), (c, d) in edges]}

    man_path = os.path.join(RAW, "manifest.json")
    manifest = json.load(open(man_path)) if os.path.exists(man_path) else []
    have = {(m["id"], m["seed"]) for m in manifest if os.path.exists(os.path.join(RAW, m["file"]))}
    pending = {}
    for p in PRODUCTS:
        seeds = [s for s in seeds_of(p, n_seeds) if (p["id"], s) not in have]
        if not seeds: continue
        w, h = size_for(p)
        r = call("/api/v1/queue/default/enqueue_batch", {"prepend": False, "batch": {
            "graph": graph(prompt_of(p), w, h), "runs": 1, "origin": "claude-ue5", "destination": "products27",
            "data": [[{"node_path": "denoise", "field_name": "seed", "items": seeds}]]}})
        for iid in r["item_ids"]: pending[iid] = p
        print("queued", p["id"], w, "x", h, len(r["item_ids"]), flush=True)
    t0 = time.time()
    while pending:
        time.sleep(4)
        for iid in list(pending):
            it = call(f"/api/v1/queue/default/i/{iid}")
            st = it["status"]
            if st in ("pending", "in_progress"): continue
            p = pending.pop(iid)
            seed = next(f["value"] for f in it["field_values"] if f["field_name"] == "seed")
            k = seeds_of(p, 16).index(seed) if seed in seeds_of(p, 16) else seed
            if st != "completed":
                print("FAILED", p["id"], seed, st, it.get("error_type"), it.get("error_message"), flush=True); continue
            img = next(v["image"]["image_name"] for v in it["session"]["results"].values() if "image" in v)
            fname = f"{p['id']}_{k}.png"
            open(os.path.join(RAW, fname), "wb").write(call(f"/api/v1/images/i/{img}/full"))
            manifest = [m for m in manifest if not (m["id"] == p["id"] and m["seed"] == seed)]
            manifest.append({"id": p["id"], "seed": seed, "index": k, "image": img, "file": fname, "size": list(size_for(p)),
                             "model": D["invoke"]["model"], "prompt": prompt_of(p)})
            json.dump(manifest, open(man_path, "w"), indent=1)
            print(f"done {p['id']} #{k} ({len(pending)} left, {time.time() - t0:.0f}s)", flush=True)
    print("paint done")


# ------------------------------------------------------------------------------------------------ the contact sheets
def sheet():
    from PIL import Image, ImageDraw
    os.makedirs(os.path.join(OUT, "sheets"), exist_ok=True)
    for kk, kd in D["kinds"].items():
        ps = [p for p in PRODUCTS if str(p["kind"]) == kk]
        files = []
        for p in ps:
            for k in range(16):
                f = os.path.join(RAW, f"{p['id']}_{k}.png")
                if os.path.exists(f): files.append((p, k, f))
        if not files: continue
        cw, ch, cols = 360, 400, 6
        rows = (len(files) + cols - 1) // cols
        S = Image.new("RGB", (cw * cols, ch * rows), (40, 40, 40)); dr = ImageDraw.Draw(S)
        for i, (p, k, f) in enumerate(files):
            im = Image.open(f).convert("RGB"); im.thumbnail((cw - 10, ch - 40))
            x, y = (i % cols) * cw, (i // cols) * ch
            S.paste(im, (x + 5 + (cw - 10 - im.width) // 2, y + 5))
            mark = " PICK" if p.get("pick", 0) == k and k not in p.get("reject", []) else (" REJ" if k in p.get("reject", []) else "")
            dr.text((x + 6, y + ch - 30), f"{p['id']} #{k}{mark}", fill=(255, 255, 255))
        out = os.path.join(OUT, "sheets", f"sheet_{kd['name']}.png"); S.save(out); print("sheet", out, len(files))


# ------------------------------------------------------------------------------------------------ the atlases
def crop_label(im):
    """the label where FLUX laid it on a backdrop (a plain or graded backdrop, a drop shadow: the test sheets of 2026-12-11): the rows and
    columns where the picture has detail (a step of more than 24 grey levels between neighbours in more than 4 % of the column's or row's
    pixels: a backdrop and a soft shadow have none, a shadow's edge is one line), 1.5 % in from their ends; the whole picture where that
    leaves less than 15 % of it"""
    import numpy as np
    a = np.asarray(im.convert("L")).astype(np.float32)
    h, w = a.shape
    gx = np.zeros_like(a); gy = np.zeros_like(a)
    gx[:, 1:] = np.abs(np.diff(a, axis=1)); gy[1:, :] = np.abs(np.diff(a, axis=0))
    e = np.maximum(gx, gy) > 24
    cols = np.where(e.mean(axis=0) > 0.04)[0]; rows = np.where(e.mean(axis=1) > 0.04)[0]
    if len(cols) < 2 or len(rows) < 2: return im
    x0, x1, y0, y1 = cols[0], cols[-1] + 1, rows[0], rows[-1] + 1
    mx, my = int((x1 - x0) * 0.015), int((y1 - y0) * 0.015)
    x0, x1, y0, y1 = x0 + mx, x1 - mx, y0 + my, y1 - my
    if (y1 - y0) * (x1 - x0) < 0.15 * w * h: return im
    return im.crop((int(x0), int(y0), int(x1), int(y1)))


def atlas():
    from PIL import Image
    import numpy as np
    A = D["atlas"]; N = A["grid"]; px = A["px"]; cell = px // N; pad = A["pad_px"]
    lab_h = int(round(cell * A["label_share"]))
    report = {}
    for kk, kd in D["kinds"].items():
        ps = [p for p in D["products"] if str(p["kind"]) == kk]
        assert len(ps) <= N * N, f"kind {kk}: {len(ps)} products for {N * N} cells"
        at = np.zeros((px, px, 3), np.uint8)
        for i, p in enumerate(ps):
            c, r = i % N, i // N
            x0, y0 = c * cell, r * cell
            blk = np.zeros((cell, cell, 3), np.uint8)
            blk[:, :] = p["body"]
            pick = p.get("pick", 0)
            f = os.path.join(RAW, f"{p['id']}_{pick}.png")
            if pick in p.get("reject", []) or not os.path.exists(f):
                ok = [k for k in range(16) if k not in p.get("reject", []) and os.path.exists(os.path.join(RAW, f"{p['id']}_{k}.png"))]
                f = os.path.join(RAW, f"{p['id']}_{ok[0]}.png") if ok else None
            if f:
                im = crop_label(Image.open(f)).convert("RGB").resize((cell - 2 * pad, lab_h - 2 * pad), Image.LANCZOS)
                lab = np.asarray(im)
                blk[pad:lab_h - pad, pad:cell - pad] = lab
                # (the label's edges repeated into its pad and down to the body strip: no other colour mipped into it)
                blk[:pad, pad:cell - pad] = lab[:1]; blk[lab_h - pad:lab_h, pad:cell - pad] = lab[-1:]
                blk[:lab_h, :pad] = blk[:lab_h, pad:pad + 1]; blk[:lab_h, cell - pad:] = blk[:lab_h, cell - pad - 1:cell - pad]
            b0, b1 = A["body_strip"]; c0, c1 = A["cap_strip"]
            blk[lab_h:int(cell * (b1 + c0) / 2)] = p["body"]
            blk[int(cell * (b1 + c0) / 2):] = p["cap"]
            at[y0:y0 + cell, x0:x0 + cell] = blk
            report[p["id"]] = {"cell": [c, r], "label": os.path.basename(f) if f else None}
        out = os.path.join(OUT, f"T_HV_Prod27_{kd['name']}.png")
        Image.fromarray(at).save(out); print("atlas", out)
    json.dump(report, open(os.path.join(OUT, "atlas_cells.json"), "w"), indent=1)


{"paint": paint, "sheet": sheet, "atlas": atlas}[CMD]()

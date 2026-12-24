"""What the tests that run in the editor share (884, 888): a PNG read in pure Python (the editor's Python has no image library) and the
frames a second counted over real time (PR #114's reviews: one decoder and one frame counter, not copies drifting apart).
"""
import struct
import time
import zlib


def lumas(path, box=(0.0, 0.0, 1.0, 1.0), every=2, col_every=4):
    """(x share, y share, luma) of every <every>th row and every <col_every>th pixel of the box (shares of the width and height) of a PNG"""
    data = open(path, "rb").read(); pos = 8; w = h = 0; ct = 6; idat = b""
    while pos + 8 <= len(data):
        ln, typ = struct.unpack(">I4s", data[pos:pos + 8]); body = data[pos + 8:pos + 8 + ln]; pos += 12 + ln
        if typ == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", body[:10])
        elif typ == b"IDAT": idat += body
        elif typ == b"IEND": break
    bpp = 4 if ct == 6 else 3; raw = zlib.decompress(idat); stride = w * bpp
    prev = bytearray(stride); x0, y0, x1, y1 = int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h)
    i = 0
    for y in range(h):
        f = raw[i]; line = bytearray(raw[i + 1:i + 1 + stride]); i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0; b = prev[x]; c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p_ = a + b - c; pa, pb, pc = abs(p_ - a), abs(p_ - b), abs(p_ - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        if y0 <= y < y1 and y % every == 0:
            for x in range(x0, x1, col_every):
                o = x * bpp
                yield ((x - x0) / max(x1 - x0, 1), (y - y0) / max(y1 - y0, 1), 0.2126 * line[o] + 0.7152 * line[o + 1] + 0.0722 * line[o + 2])


def rgb_mean(path, box=(0.0, 0.0, 1.0, 1.0), every=2):
    """the mean red, green and blue (0-255) of a part of a PNG (a box in fractions of its size), every `every`th pixel"""
    data = open(path, "rb").read(); pos = 8; w = h = 0; ct = 6; idat = b""
    while pos + 8 <= len(data):
        ln, typ = struct.unpack(">I4s", data[pos:pos + 8]); body = data[pos + 8:pos + 8 + ln]; pos += 12 + ln
        if typ == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", body[:10])
        elif typ == b"IDAT": idat += body
        elif typ == b"IEND": break
    bpp = 4 if ct == 6 else 3; raw = zlib.decompress(idat); stride = w * bpp
    x0, y0 = int(box[0] * w), int(box[1] * h); x1, y1 = min(w, int(box[2] * w)), min(h, int(box[3] * h))
    prev = bytearray(stride); i = 0; sr = sg = sb = 0.0; n = 0
    for y in range(min(h, y1)):
        f = raw[i]; line = bytearray(raw[i + 1:i + 1 + stride]); i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0; b = prev[x]; c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p_ = a + b - c; pa, pb, pc = abs(p_ - a), abs(p_ - b), abs(p_ - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        if y >= y0 and (y - y0) % every == 0:
            for x in range(x0, x1, every):
                sr += line[x * bpp]; sg += line[x * bpp + 1]; sb += line[x * bpp + 2]; n += 1
    return (sr / n, sg / n, sb / n) if n else (0.0, 0.0, 0.0)


def pixels(path, box_px):
    """the luma of every pixel of a box given in pixels (x0, y0, x1, y1) of a PNG, as rows"""
    data = open(path, "rb").read(); pos = 8; w = h = 0; ct = 6; idat = b""
    while pos + 8 <= len(data):
        ln, typ = struct.unpack(">I4s", data[pos:pos + 8]); body = data[pos + 8:pos + 8 + ln]; pos += 12 + ln
        if typ == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", body[:10])
        elif typ == b"IDAT": idat += body
        elif typ == b"IEND": break
    bpp = 4 if ct == 6 else 3; raw = zlib.decompress(idat); stride = w * bpp
    x0, y0, x1, y1 = [int(v) for v in box_px]; x1 = min(x1, w); y1 = min(y1, h)
    prev = bytearray(stride); out = []; i = 0
    for y in range(min(h, y1)):
        f = raw[i]; line = bytearray(raw[i + 1:i + 1 + stride]); i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0; b = prev[x]; c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p_ = a + b - c; pa, pb, pc = abs(p_ - a), abs(p_ - b), abs(p_ - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        if y >= y0:
            out.append([0.2126 * line[x * bpp] + 0.7152 * line[x * bpp + 1] + 0.0722 * line[x * bpp + 2] for x in range(x0, x1)])
    return out


def box_columns(path, boxes, every=2):
    """the mean luma of each pixel column of each box (shares of the picture: (x0, y0, x1, y1)), over every <every>th row; one decoding, stopped
    under the lowest box: ([[luma, ...], ...], (w, h)) (the list of 2026-12-24's PR 3: a branch followed by the way its columns move)"""
    data = open(path, "rb").read(); pos = 8; w = h = 0; ct = 6; idat = b""
    while pos + 8 <= len(data):
        ln, typ = struct.unpack(">I4s", data[pos:pos + 8]); body = data[pos + 8:pos + 8 + ln]; pos += 12 + ln
        if typ == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", body[:10])
        elif typ == b"IDAT": idat += body
        elif typ == b"IEND": break
    bpp = 4 if ct == 6 else 3; raw = zlib.decompress(idat); stride = w * bpp
    px = [(max(0, int(a * w)), max(0, int(b * h)), min(w, int(c * w)), min(h, int(d * h))) for a, b, c, d in boxes]
    sums = [[0.0] * max(0, c - a) for a, b, c, d in px]; rows = [0] * len(px)
    prev = bytearray(stride); i = 0
    for y in range(min(h, max([b[3] for b in px] + [0]))):
        f = raw[i]; line = bytearray(raw[i + 1:i + 1 + stride]); i += 1 + stride
        for x in range(stride if f else 0):
            a = line[x - bpp] if x >= bpp else 0; b = prev[x]; c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p_ = a + b - c; pa, pb, pc = abs(p_ - a), abs(p_ - b), abs(p_ - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        for k, (x0, y0, x1, y1) in enumerate(px):
            if not (y0 <= y < y1) or (y - y0) % every: continue
            s = sums[k]; rows[k] += 1
            for x in range(x0, x1):
                o = x * bpp; s[x - x0] += 0.2126 * line[o] + 0.7152 * line[o + 1] + 0.0722 * line[o + 2]
    return [[v / rows[k] if rows[k] else 0.0 for v in s] for k, s in enumerate(sums)], (w, h)


def rgb_points(path, pts):
    """the red, green and blue (0-255) of a PNG at each (x share, y share) of pts (None outside it), and its size: ([rgb or None], (w, h));
    one decoding, only the rows asked kept (the list of 2026-12-14's PR 14: the grass's roots against the ground, point by point)"""
    data = open(path, "rb").read(); pos = 8; w = h = 0; ct = 6; idat = b""
    while pos + 8 <= len(data):
        ln, typ = struct.unpack(">I4s", data[pos:pos + 8]); body = data[pos + 8:pos + 8 + ln]; pos += 12 + ln
        if typ == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", body[:10])
        elif typ == b"IDAT": idat += body
        elif typ == b"IEND": break
    bpp = 4 if ct == 6 else 3; raw = zlib.decompress(idat); stride = w * bpp
    want = {}
    for k, (u, v) in enumerate(pts):
        x, y = int(u * w), int(v * h)
        if 0 <= x < w and 0 <= y < h: want.setdefault(y, []).append((k, x))
    out = [None] * len(pts); prev = bytearray(stride); i = 0
    for y in range(h):
        if not want: break
        f = raw[i]; line = bytearray(raw[i + 1:i + 1 + stride]); i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0; b = prev[x]; c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p_ = a + b - c; pa, pb, pc = abs(p_ - a), abs(p_ - b), abs(p_ - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        for k, x in want.pop(y, []):
            o = x * bpp; out[k] = (line[o], line[o + 1], line[o + 2])
    return out, (w, h)


def shifted_diff(a, b, reach=3, margin=6, hole=0):
    """the least mean absolute luma difference between two equal boxes of pixels (rows) over whole-pixel shifts of b within reach, the
    box's margin left out, and a square hole of that half size at its middle (what is drawn at a fixed place on the screen, the minimap's
    arrow): (difference, dx, dy)"""
    best = None
    h, w = len(a), len(a[0]) if a else 0
    hx0, hx1, hy0, hy1 = w // 2 - hole, w // 2 + hole, h // 2 - hole, h // 2 + hole
    for dy in range(-reach, reach + 1):
        for dx in range(-reach, reach + 1):
            s = 0.0; n = 0
            for y in range(margin, h - margin, 1):
                ra, rb = a[y], b[y + dy]
                for x in range(margin, w - margin, 1):
                    if hole and hx0 <= x < hx1 and hy0 <= y < hy1: continue
                    s += abs(ra[x] - rb[x + dx]); n += 1
            d = s / max(n, 1)
            if best is None or d < best[0]: best = (d, dx, dy)
    return best


def grain(path, box=(0.0, 0.0, 1.0, 1.0)):
    """a picture's grain in a box (fractions of its size): the mean absolute difference of each pixel's luma from its 5 x 5 neighbourhood's
    mean. A texture changed under the same colour (the ground's layers keep the world's hue and change only the detail) changes it where
    the box's mean luma hardly moves (the list of 2026-12-14's PR 6: a field's tilled soil 0.107 of it, its mean luma 0.4)"""
    # (the editor's Python has no Pillow: the box's every pixel by lumas' own decoder, every row and column, then a summed-area table)
    rows = {}
    for fx, fy, l_ in lumas(path, box, 1, 1):
        rows.setdefault(fy, []).append(l_)
    g = [rows[k] for k in sorted(rows)]
    h, w = len(g), min((len(r) for r in g), default=0)
    if h < 5 or w < 5: return 0.0
    S = [[0.0] * (w + 1) for _ in range(h + 1)]
    for y in range(h):
        acc = 0.0; ry = g[y]; Sy = S[y + 1]; Sp = S[y]
        for x in range(w):
            acc += ry[x]; Sy[x + 1] = Sp[x + 1] + acc
    tot = 0.0; n = 0
    for y in range(2, h - 2):
        for x in range(2, w - 2):
            m = (S[y + 3][x + 3] - S[y - 2][x + 3] - S[y + 3][x - 2] + S[y - 2][x - 2]) / 25.0
            tot += abs(g[y][x] - m); n += 1
    return tot / max(1, n)


def grid(path, box=(0.0, 0.0, 1.0, 1.0), nx=8, ny=6, every=2):
    """the mean luma of each of nx x ny cells over the box"""
    S = [[0.0] * nx for _ in range(ny)]; N = [[0] * nx for _ in range(ny)]
    for u, v, l in lumas(path, box, every):
        gx, gy = min(nx - 1, int(u * nx)), min(ny - 1, int(v * ny))
        S[gy][gx] += l; N[gy][gx] += 1
    return [[S[j][k] / max(N[j][k], 1) for k in range(nx)] for j in range(ny)]


def stats(path, box=(0.0, 0.0, 1.0, 1.0), every=4):
    """the mean and standard deviation of the luma (0-255) over the box"""
    vals = [l for _, _, l in lumas(path, box, every)]
    m = sum(vals) / max(len(vals), 1)
    return m, (sum((v - m) ** 2 for v in vals) / max(len(vals), 1)) ** 0.5


def luma_diff(a_path, b_path, nx=8, ny=6):
    """the mean of the cells' absolute luma differences between two pictures"""
    a, b = grid(a_path, nx=nx, ny=ny, every=4), grid(b_path, nx=nx, ny=ny, every=4)
    return round(sum(abs(a[j][i] - b[j][i]) for j in range(ny) for i in range(nx)) / float(nx * ny), 2)


def frames(sec=10.0):
    """a generator stepped once a frame by the test's tick: the frames a second over sec of real time, and the 95th percentile frame
    time (the first three frames left out)"""
    n = 0; t0 = time.time(); last = t0; dts = []
    while time.time() - t0 < sec:
        yield; t_ = time.time(); dts.append((t_ - last) * 1000.0); last = t_; n += 1
    dts = sorted(dts[3:]) or [0.0]
    return {"fps": round(n / (time.time() - t0), 1), "p95_ms": round(dts[min(len(dts) - 1, int(len(dts) * 0.95))], 1)}

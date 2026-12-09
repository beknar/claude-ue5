"""The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 8: the pictures of Heaven's towers' signs,
for 972_towers25.py (tower, town):
  - the bathrooms' plates (MEN, WOMEN, ALL-GENDER, each with its pictogram), the conference rooms' (CONFERENCE A to D, 1 to 3, BOARDROOM): white
    on a slate plate, 512 x 192 (the plate 50 x 18.75 cm);
  - EXIT: white on green, 512 x 192 (60 x 22.5 cm), hung over the lobby's doors;
  - each tower's name (RDTower24.cpp's RDT24Names, "<NAME> TOWER"): white capitals on a dark plate with a thin light rule, 1024 x 224 (240 x 52.5 cm),
    in the lobby and over the tower's door in the street.
Written as sign_<KEY>.png into the folder given (SourceArt/heaven_tower/signs25: pictures are not committed). Every word is checked to fit inside
its plate's margin before it is saved (the script stops on one that does not).
Args: out_dir [font.ttf]. Needs Pillow (the amv-maker venv)."""
import os, sys
from PIL import Image, ImageDraw, ImageFont

OUT = sys.argv[1] if len(sys.argv) > 1 else "signs25"
FONT = sys.argv[2] if len(sys.argv) > 2 else next((f for f in (r"C:\Windows\Fonts\segoeuib.ttf", r"C:\Windows\Fonts\arialbd.ttf") if os.path.exists(f)), None)
assert FONT, "no font: give a .ttf"
# (RDTower24.cpp's RDT24Names: change one, change the other)
NAMES = ["Meridian", "Aurora", "Summit", "Halcyon", "Zenith", "Apex", "Lumen", "Vantage", "Crestline", "Solace", "Beacon", "Skyline"]
SLATE, WHITE, GREEN, DARK, RULE = (58, 64, 72), (244, 244, 240), (0, 132, 61), (30, 33, 38), (170, 176, 182)
MARGIN = 0.08          # (the words kept this share of the plate's height in from every edge)


def fit(draw, text, w, h, size0):
    """the largest font size (from size0 down) whose text fits w x h"""
    s = size0
    while s > 8:
        f = ImageFont.truetype(FONT, s)
        b = draw.textbbox((0, 0), text, font=f)
        if b[2] - b[0] <= w and b[3] - b[1] <= h: return f, b
        s -= 2
    raise SystemExit(f"tower25_signs: {text!r} does not fit {w} x {h}")


def person(d, cx, top, h, kind, col):
    """a restroom pictogram: a head and a body (a man's straight, a woman's dress), h px tall from top"""
    r = h * 0.11
    d.ellipse((cx - r, top, cx + r, top + 2 * r), fill=col)
    y0 = top + 2 * r + h * 0.04; y1 = top + h
    if kind == "man":
        d.rectangle((cx - h * 0.15, y0, cx + h * 0.15, y0 + h * 0.42), fill=col)
        d.rectangle((cx - h * 0.13, y0 + h * 0.40, cx - h * 0.02, y1), fill=col)
        d.rectangle((cx + h * 0.02, y0 + h * 0.40, cx + h * 0.13, y1), fill=col)
    else:
        d.polygon([(cx - h * 0.08, y0), (cx + h * 0.08, y0), (cx + h * 0.22, y0 + h * 0.55), (cx - h * 0.22, y0 + h * 0.55)], fill=col)
        d.rectangle((cx - h * 0.10, y0 + h * 0.55, cx - h * 0.02, y1), fill=col)
        d.rectangle((cx + h * 0.02, y0 + h * 0.55, cx + h * 0.10, y1), fill=col)


def plate(key, text, bg, fg, w=512, h=192, icons=()):
    im = Image.new("RGB", (w, h), bg); d = ImageDraw.Draw(im)
    m = int(h * MARGIN)
    d.rectangle((3, 3, w - 4, h - 4), outline=tuple(min(255, c + 40) for c in bg), width=3)
    x0 = m
    if icons:
        ih = h - 2 * m - 10
        for i, k in enumerate(icons):
            person(d, x0 + ih * 0.25 + i * ih * 0.42, m + 5, ih, k, fg)
        x0 += int(ih * 0.25 + len(icons) * ih * 0.42 + ih * 0.1)
        d.line((x0, m + 8, x0, h - m - 8), fill=fg, width=3); x0 += 14
    f, b = fit(d, text, w - x0 - m, h - 2 * m, int(h * 0.6))
    tw, th = b[2] - b[0], b[3] - b[1]
    x = x0 + (w - x0 - m - tw) / 2 - b[0]; y = (h - th) / 2 - b[1]
    d.text((x, y), text, font=f, fill=fg)
    assert x + b[0] >= x0 - 1 and x + b[2] <= w - m + 1 and y + b[1] >= m - 1 and y + b[3] <= h - m + 1, (key, "outside its margin")
    im.save(os.path.join(OUT, f"sign_{key}.png"))
    return key


def name_plate(name):
    w, h = 1024, 224
    im = Image.new("RGB", (w, h), DARK); d = ImageDraw.Draw(im)
    m = int(h * MARGIN) + 8
    d.rectangle((10, 10, w - 11, h - 11), outline=RULE, width=3)
    text = f"{name.upper()}  TOWER"
    f, b = fit(d, text, w - 2 * m - 20, h - 2 * m - 30, int(h * 0.5))
    tw, th = b[2] - b[0], b[3] - b[1]
    x = (w - tw) / 2 - b[0]; y = (h - th) / 2 - b[1] - 8
    d.text((x, y), text, font=f, fill=WHITE)
    d.line((w * 0.3, y + b[3] + 14, w * 0.7, y + b[3] + 14), fill=RULE, width=3)
    key = "NAME_" + name.upper()
    im.save(os.path.join(OUT, f"sign_{key}.png"))
    return key


os.makedirs(OUT, exist_ok=True)
made = [plate("MEN", "MEN", SLATE, WHITE, icons=("man",)), plate("WOMEN", "WOMEN", SLATE, WHITE, icons=("woman",)),
        plate("ALLGENDER", "ALL-GENDER", SLATE, WHITE, icons=("man", "woman")), plate("BOARDROOM", "BOARDROOM", SLATE, WHITE),
        plate("EXIT", "EXIT", GREEN, WHITE)]
for k in ("A", "B", "C", "D", "1", "2", "3"): made.append(plate(f"CONF_{k}", f"CONFERENCE {k}", SLATE, WHITE))
for n in NAMES: made.append(name_plate(n))
print("tower25_signs:", len(made), "pictures in", OUT, ":", ", ".join(made))

"""The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 9: the pictures of Heaven's stop sign and
its square's kiosk signs, for 973_hotel25.py (stop, kiosk):
  - stop_face.png: a regular octagon (flat top) in stop red with a white rim and STOP in white capitals, 512 x 512 RGBA, transparent outside the
    octagon (the face's material is masked by the picture's alpha); the octagon's flats 500 px apart (the sign's 76 cm face less 1 cm round);
  - kiosk_<KEY>.png: each kiosk trade's words (RDList25g.cpp's RDL25gKiosk: change one, change the other), white capitals on a dark blue board
    with a thin light rule, 1024 x 246 (the board 150 x 36 cm).
Written into the folder given (SourceArt/heaven/signs25: pictures are not committed). Every word is checked to fit inside its margin before
it is saved (the script stops on one that does not).
Args: out_dir [font.ttf]. Needs Pillow (the amv-maker venv)."""
import math, os, sys
from PIL import Image, ImageDraw, ImageFont

OUT = sys.argv[1] if len(sys.argv) > 1 else "signs25"
FONT = sys.argv[2] if len(sys.argv) > 2 else next((f for f in (r"C:\Windows\Fonts\arialbd.ttf", r"C:\Windows\Fonts\segoeuib.ttf") if os.path.exists(f)), None)
assert FONT, "no font: give a .ttf"
# (the kiosk trades in RDList17b.cpp's order (RDTrades17's modern names): the key and the words on the board)
KIOSK = [("SPORTS", "SPORTING GOODS"), ("OUTDOOR", "OUTDOOR GEAR"), ("SAFETY", "SAFETY GEAR"), ("JEWELLER", "JEWELLERY"), ("PHARMACY", "PHARMACY"),
         ("FOOD", "FOOD TRUCK"), ("PRINT", "PRINT SHOP"), ("BOOKS", "BOOKS"), ("HERBS", "HERBALIST"), ("HARDWARE", "HARDWARE"),
         ("ELECTRONICS", "ELECTRONICS"), ("NOVELTY", "NOVELTIES")]
RED, WHITE, BOARD, RULE = (178, 18, 22), (246, 246, 242), (14, 34, 78), (150, 170, 200)


def fit(draw, text, w, h, size0):
    """the largest font size (from size0 down) whose text fits w x h"""
    s = size0
    while s > 8:
        f = ImageFont.truetype(FONT, s)
        b = draw.textbbox((0, 0), text, font=f)
        if b[2] - b[0] <= w and b[3] - b[1] <= h: return f, b
        s -= 2
    raise SystemExit(f"hotel25_signs: {text!r} does not fit {w} x {h}")


def octagon(cx, cy, inr):
    """a regular octagon with a flat top, inr its inradius (half the flats' distance)"""
    r = inr / math.cos(math.pi / 8)
    return [(cx + r * math.cos(math.radians(22.5 + 45 * k)), cy + r * math.sin(math.radians(22.5 + 45 * k))) for k in range(8)]


def stop_face():
    n = 512; s = 4          # (drawn 4 times larger and scaled down: smooth edges in the alpha)
    im = Image.new("RGBA", (n * s, n * s), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    c = n * s / 2
    d.polygon(octagon(c, c, 250 * s), fill=WHITE + (255,))
    d.polygon(octagon(c, c, 232 * s), fill=RED + (255,))
    f, b = fit(d, "STOP", int(330 * s), int(150 * s), int(190 * s))
    tw, th = b[2] - b[0], b[3] - b[1]
    x = c - tw / 2 - b[0]; y = c - th / 2 - b[1]
    d.text((x, y), "STOP", font=f, fill=WHITE + (255,))
    # (the words inside the red: their box within the inner octagon's inscribed square's height and the flats' width less a margin)
    assert x + b[0] > c - 232 * s and x + b[2] < c + 232 * s and y + b[1] > c - 120 * s and y + b[3] < c + 120 * s, "STOP outside the red"
    im = im.resize((n, n), Image.LANCZOS)
    im.save(os.path.join(OUT, "stop_face.png"))
    return "stop_face"


def kiosk(key, words):
    w, h = 1024, 246
    im = Image.new("RGB", (w, h), BOARD); d = ImageDraw.Draw(im)
    m = 22
    d.rectangle((8, 8, w - 9, h - 9), outline=RULE, width=4)
    f, b = fit(d, words, w - 2 * m - 40, h - 2 * m - 30, int(h * 0.62))
    tw, th = b[2] - b[0], b[3] - b[1]
    x = (w - tw) / 2 - b[0]; y = (h - th) / 2 - b[1]
    d.text((x, y), words, font=f, fill=WHITE)
    assert x + b[0] >= m and x + b[2] <= w - m and y + b[1] >= m and y + b[3] <= h - m, (key, "outside its margin")
    im.save(os.path.join(OUT, f"kiosk_{key}.png"))
    return key


os.makedirs(OUT, exist_ok=True)
made = [stop_face()] + [kiosk(k, wds) for k, wds in KIOSK]
print("hotel25_signs:", len(made), "pictures in", OUT, ":", ", ".join(made))

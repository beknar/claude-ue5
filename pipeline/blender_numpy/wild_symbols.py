"""The wilderness map's symbols (the user's spec of 2026-11-03: "points of interest are represented by stylized symbols, like
villages, towns, major cities, camps, lone houses in the wilderness, spawn points, ruins, ancient ritual sites, caves, monster
lairs"): drawn by this script (our own designs: ivory figures with a dark outline and a soft shadow), 256 px each, as
wmap_<kind>.png, and the map's fog (wmap_fog.png, a tiling cloud) and her cursor ring (wmap_select.png).
    python wild_symbols.py <out_dir>      (Pillow, numpy)
887_wilderness.py symbols <out_dir> imports them into brokenspire's UIArt."""
import math
import sys, os, math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

S = 1024                    # drawn at 4x, reduced to 256
IVORY = (236, 228, 208, 255); INK = (34, 30, 27, 255); SHADE = (196, 186, 160, 255)
W = max(10, S // 34)        # the outline's width


def canvas():
    return Image.new("RGBA", (S, S), (0, 0, 0, 0))


def finish(fig):
    """an outline round the figure (its alpha grown), a shadow under it, reduced"""
    a = np.array(fig)[..., 3]
    grown = Image.fromarray(a).filter(ImageFilter.MaxFilter(2 * W + 1))
    out = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    sh = Image.new("RGBA", (S, S), (0, 0, 0, 0)); sh.putalpha(grown.filter(ImageFilter.GaussianBlur(S // 40)).point(lambda v: int(v * 0.55)))
    out.alpha_composite(sh, (S // 60, S // 45))
    ink = Image.new("RGBA", (S, S), INK); ink.putalpha(grown)
    out.alpha_composite(ink)
    out.alpha_composite(fig)
    return out.resize((256, 256), Image.LANCZOS)


def poly(d, pts, fill=IVORY):
    d.polygon([(x * S, y * S) for x, y in pts], fill=fill)


def rect(d, x0, y0, x1, y1, fill=IVORY):
    d.rectangle([x0 * S, y0 * S, x1 * S, y1 * S], fill=fill)


def ell(d, x0, y0, x1, y1, fill=IVORY):
    d.ellipse([x0 * S, y0 * S, x1 * S, y1 * S], fill=fill)


def cut(fig, draw_fn):
    """holes through the figure (doors, windows): drawn on a mask and taken out of the alpha"""
    m = Image.new("L", (S, S), 0); draw_fn(ImageDraw.Draw(m))
    a = np.array(fig); a[..., 3] = np.where(np.array(m) > 0, 0, a[..., 3]); return Image.fromarray(a)


def town():
    f = canvas(); d = ImageDraw.Draw(f)
    rect(d, 0.18, 0.48, 0.82, 0.86)                                    # the wall
    for i in range(6): rect(d, 0.18 + i * 0.112, 0.42, 0.18 + i * 0.112 + 0.07, 0.49)   # its crenels
    for x0 in (0.12, 0.70):                                            # two towers with pointed roofs
        rect(d, x0, 0.34, x0 + 0.18, 0.86); poly(d, [(x0 - 0.03, 0.35), (x0 + 0.09, 0.12), (x0 + 0.21, 0.35)])
    return finish(cut(f, lambda m: m.chord([0.40 * S, 0.58 * S, 0.60 * S, 0.98 * S], 180, 360, fill=255) or m.rectangle([0.40 * S, 0.78 * S, 0.60 * S, 0.86 * S], fill=255)))


def city():
    f = canvas(); d = ImageDraw.Draw(f)
    rect(d, 0.10, 0.56, 0.90, 0.88)
    for i in range(8): rect(d, 0.10 + i * 0.1, 0.51, 0.10 + i * 0.1 + 0.06, 0.57)
    rect(d, 0.36, 0.22, 0.64, 0.88)                                    # the keep
    for i in range(3): rect(d, 0.36 + i * 0.1, 0.17, 0.36 + i * 0.1 + 0.07, 0.23)
    for x0 in (0.06, 0.76):
        rect(d, x0, 0.40, x0 + 0.18, 0.88); poly(d, [(x0 - 0.03, 0.41), (x0 + 0.09, 0.22), (x0 + 0.21, 0.41)])
    rect(d, 0.495, 0.04, 0.515, 0.18); poly(d, [(0.515, 0.04), (0.66, 0.08), (0.515, 0.12)])     # its banner
    f = cut(f, lambda m: m.chord([0.43 * S, 0.66 * S, 0.57 * S, 0.98 * S], 180, 360, fill=255) or m.rectangle([0.43 * S, 0.82 * S, 0.57 * S, 0.88 * S], fill=255))
    return finish(f)


def house_at(d, x, y, s):
    rect(d, x - 0.16 * s, y - 0.12 * s, x + 0.16 * s, y + 0.18 * s)
    poly(d, [(x - 0.22 * s, y - 0.10 * s), (x, y - 0.34 * s), (x + 0.22 * s, y - 0.10 * s)])


def village():
    # three houses, each outlined on its own (drawn together their outlines ran into one blob)
    out = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    for x, y, s in ((0.50, 0.40, 0.95), (0.26, 0.66, 0.9), (0.74, 0.66, 0.9)):
        f = canvas(); house_at(ImageDraw.Draw(f), x, y, s); out.alpha_composite(finish(f))
    return out


def house():
    f = canvas(); d = ImageDraw.Draw(f)
    rect(d, 0.62, 0.20, 0.72, 0.44)                                   # its chimney
    house_at(d, 0.50, 0.58, 1.6)
    f = cut(f, lambda m: m.rectangle([0.44 * S, 0.66 * S, 0.56 * S, 0.87 * S], fill=255))
    return finish(f)


def farmstead():
    # (the list of 2026-11-10: "the small farm holdings should be noted on the large map"): a barn with its gambrel roof over three
    # rows of a field
    f = canvas(); d = ImageDraw.Draw(f)
    rect(d, 0.22, 0.36, 0.78, 0.66)                                    # the barn
    poly(d, [(0.16, 0.38), (0.28, 0.20), (0.50, 0.10), (0.72, 0.20), (0.84, 0.38)])   # its roof
    for k in range(3): rect(d, 0.10, 0.72 + k * 0.075, 0.90, 0.72 + k * 0.075 + 0.04)  # the field's rows
    f = cut(f, lambda m: (m.rectangle([0.42 * S, 0.46 * S, 0.58 * S, 0.66 * S], fill=255), m.rectangle([0.44 * S, 0.22 * S, 0.56 * S, 0.30 * S], fill=255)))
    return finish(f)


def camp():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.10, 0.84), (0.42, 0.24), (0.74, 0.84)])                # a tent
    rect(d, 0.405, 0.16, 0.435, 0.30)
    poly(d, [(0.70, 0.86), (0.80, 0.56), (0.86, 0.68), (0.92, 0.50), (0.96, 0.86)])   # its fire
    return finish(cut(f, lambda m: m.polygon([(0.34 * S, 0.84 * S), (0.42 * S, 0.54 * S), (0.50 * S, 0.84 * S)], fill=255)))


def spawn():
    # three claw slashes, tapered at both ends
    out = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    for k in range(3):
        f = canvas(); d = ImageDraw.Draw(f); o = (k - 1) * 0.22
        poly(d, [(0.30 + o, 0.10), (0.37 + o, 0.16), (0.78 + o * 0.6, 0.86), (0.72 + o * 0.6, 0.90), (0.62 + o * 0.6, 0.78)])
        out.alpha_composite(finish(f))
    return out


def ruins():
    f = canvas(); d = ImageDraw.Draw(f)
    rect(d, 0.16, 0.30, 0.32, 0.86); rect(d, 0.12, 0.24, 0.36, 0.31)   # a column
    poly(d, [(0.48, 0.86), (0.48, 0.48), (0.55, 0.42), (0.60, 0.50), (0.64, 0.46), (0.64, 0.86)])   # a broken one
    poly(d, [(0.62, 0.86), (0.92, 0.78), (0.94, 0.86)])                 # its fallen piece
    rect(d, 0.08, 0.86, 0.94, 0.92)
    return finish(f)


def ritual():
    f = canvas(); d = ImageDraw.Draw(f)
    for x, h in ((0.14, 0.50), (0.38, 0.70), (0.62, 0.70), (0.86, 0.50)):
        d.rounded_rectangle([(x - 0.08) * S, (0.88 - h) * S, (x + 0.08) * S, 0.88 * S], radius=int(0.06 * S), fill=IVORY)
    rect(d, 0.28, 0.16, 0.72, 0.23)                                     # a lintel over the middle pair
    return finish(f)


def cave():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.04, 0.88), (0.20, 0.46), (0.36, 0.38), (0.52, 0.16), (0.70, 0.30), (0.84, 0.44), (0.96, 0.88)])
    return finish(cut(f, lambda m: m.chord([0.32 * S, 0.50 * S, 0.68 * S, 1.24 * S], 180, 360, fill=255)))


def lair():
    f = canvas(); d = ImageDraw.Draw(f)
    ell(d, 0.24, 0.26, 0.76, 0.74)                                      # a skull
    rect(d, 0.34, 0.62, 0.66, 0.84)
    poly(d, [(0.26, 0.40), (0.04, 0.10), (0.36, 0.30)]); poly(d, [(0.74, 0.40), (0.96, 0.10), (0.64, 0.30)])   # its horns
    f = cut(f, lambda m: (m.ellipse([0.32 * S, 0.40 * S, 0.46 * S, 0.54 * S], fill=255), m.ellipse([0.54 * S, 0.40 * S, 0.68 * S, 0.54 * S], fill=255),
                          [m.rectangle([(0.37 + k * 0.09) * S, 0.72 * S, (0.41 + k * 0.09) * S, 0.84 * S], fill=255) for k in range(3)]))
    return finish(f)


def horse():
    # (the list of 2026-11-16, item 10: "there should be a marker on the mini map and on the large map for the player horse"): a
    # horse's head and neck in profile, its mane in a few locks, an eye
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.30, 0.92), (0.34, 0.58), (0.40, 0.36), (0.48, 0.22), (0.54, 0.12), (0.58, 0.22), (0.66, 0.24), (0.80, 0.40),
             (0.92, 0.56), (0.90, 0.64), (0.80, 0.66), (0.66, 0.56), (0.60, 0.60), (0.62, 0.92)])
    for k in range(4):                                                  # its mane
        y = 0.30 + k * 0.14
        poly(d, [(0.38 - 0.02 * k, y), (0.24 - 0.02 * k, y + 0.10), (0.36 - 0.02 * k, y + 0.12)])
    return finish(cut(f, lambda m: m.ellipse([0.60 * S, 0.33 * S, 0.66 * S, 0.39 * S], fill=255)))


def lookout():
    # (the list of 2026-11-20's tenth phase: a region's lookout): a round watchtower, its battlements, an eye of a window and its doorway
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.30, 0.90), (0.34, 0.34), (0.66, 0.34), (0.70, 0.90)])   # its shaft, narrowing up
    rect(d, 0.24, 0.24, 0.76, 0.36)                                     # its top's ledge
    for k in range(4): rect(d, 0.24 + k * 0.15, 0.10, 0.31 + k * 0.15, 0.25)   # the battlements
    rect(d, 0.20, 0.88, 0.80, 0.94)
    f = cut(f, lambda m: (m.ellipse([0.44 * S, 0.44 * S, 0.56 * S, 0.56 * S], fill=255), m.chord([0.42 * S, 0.68 * S, 0.58 * S, 1.02 * S], 180, 360, fill=255),
                          m.rectangle([0.42 * S, 0.85 * S, 0.58 * S, 0.90 * S], fill=255)))
    return finish(f)


def waystone():
    # (the list of 2026-11-20's sixteenth phase: a waystone): a tall stone rounded at its top on a low plinth, a rune cut through it
    f = canvas(); d = ImageDraw.Draw(f)
    d.rounded_rectangle([0.34 * S, 0.10 * S, 0.66 * S, 0.84 * S], radius=int(0.16 * S), fill=IVORY)
    rect(d, 0.22, 0.80, 0.78, 0.92)
    f = cut(f, lambda m: (m.line([(0.50 * S, 0.24 * S), (0.50 * S, 0.66 * S)], fill=255, width=int(0.05 * S)),
                          m.line([(0.50 * S, 0.36 * S), (0.40 * S, 0.28 * S)], fill=255, width=int(0.04 * S)),
                          m.line([(0.50 * S, 0.36 * S), (0.60 * S, 0.28 * S)], fill=255, width=int(0.04 * S)),
                          m.line([(0.50 * S, 0.52 * S), (0.40 * S, 0.60 * S)], fill=255, width=int(0.04 * S)),
                          m.line([(0.50 * S, 0.52 * S), (0.60 * S, 0.60 * S)], fill=255, width=int(0.04 * S))))
    return finish(f)


def village_of(mark):
    """(the list of 2026-12-25: the forge, holy and arcane villages): the village's two houses with its own building behind them"""
    out = Image.new("RGBA", (256, 256), (0, 0, 0, 0)); f = canvas(); mark(ImageDraw.Draw(f)); out.alpha_composite(finish(f))
    for x, y, s in ((0.24, 0.70, 0.86), (0.76, 0.70, 0.86)): f = canvas(); house_at(ImageDraw.Draw(f), x, y, s); out.alpha_composite(finish(f))
    return out


def villageforge():
    def mark(d):                                                       # a furnace, its two chimneys, a wheel of teeth over it
        rect(d, 0.34, 0.44, 0.66, 0.86); rect(d, 0.36, 0.10, 0.45, 0.46); rect(d, 0.56, 0.20, 0.64, 0.46); rect(d, 0.34, 0.08, 0.47, 0.13); rect(d, 0.54, 0.18, 0.66, 0.23)
        for k in range(8): a = math.pi * k / 4; x, y = 0.5 + 0.12 * math.cos(a), 0.62 + 0.12 * math.sin(a); ell(d, x - 0.032, y - 0.032, x + 0.032, y + 0.032, INK)
        ell(d, 0.39, 0.51, 0.61, 0.73, INK); ell(d, 0.445, 0.565, 0.555, 0.675)
    return village_of(mark)


def villageholy():
    def mark(d):                                                       # a temple's dome, its pillars and the ring over it
        d.pieslice([0.33 * S, 0.24 * S, 0.67 * S, 0.62 * S], 180, 360, fill=IVORY); rect(d, 0.31, 0.43, 0.69, 0.49)
        for x in (0.33, 0.42, 0.51, 0.60): rect(d, x, 0.49, x + 0.05, 0.86)
        d.ellipse([0.43 * S, 0.05 * S, 0.57 * S, 0.19 * S], outline=IVORY, width=int(0.03 * S)); rect(d, 0.485, 0.18, 0.515, 0.26)
    return village_of(mark)


def villagewaste():
    def mark(d):                                                       # (the list of 2026-12-26, PR 7) a water tower of scrap on its legs, a wind pump's wheel beside it
        rect(d, 0.30, 0.16, 0.56, 0.42); poly(d, [(0.28, 0.17), (0.43, 0.06), (0.58, 0.17)]); rect(d, 0.33, 0.42, 0.37, 0.86); rect(d, 0.49, 0.42, 0.53, 0.86); rect(d, 0.33, 0.58, 0.53, 0.62)
        for y in (0.24, 0.33): rect(d, 0.31, y, 0.55, y + 0.015, INK)
        rect(d, 0.70, 0.26, 0.735, 0.86)
        for k in range(6): a = math.pi * k / 3 + 0.3; poly(d, [(0.717 + r * math.cos(a + b), 0.26 + r * math.sin(a + b)) for r, b in ((0.03, -0.5), (0.15, -0.2), (0.15, 0.2), (0.03, 0.5))])
    return village_of(mark)


def villagearcane():
    def mark(d):                                                       # a spire and the star over it
        poly(d, [(0.41, 0.86), (0.46, 0.30), (0.50, 0.22), (0.54, 0.30), (0.59, 0.86)]); poly(d, [(0.36, 0.60), (0.42, 0.52), (0.42, 0.66)]); poly(d, [(0.64, 0.60), (0.58, 0.52), (0.58, 0.66)])
        poly(d, [(0.50, 0.01), (0.53, 0.09), (0.61, 0.12), (0.53, 0.15), (0.50, 0.23), (0.47, 0.15), (0.39, 0.12), (0.47, 0.09)])
    return village_of(mark)


# ---- (the list of 2026-12-26: the dinosaur steppes' and the wasteland's places)
def fort():
    f = canvas(); d = ImageDraw.Draw(f)
    for i in range(7): x = 0.10 + i * 0.115; poly(d, [(x, 0.86), (x, 0.50 + 0.05 * (i % 2)), (x + 0.055, 0.40 + 0.05 * (i % 2)), (x + 0.11, 0.50 + 0.05 * (i % 2)), (x + 0.11, 0.86)])   # spiked plates
    rect(d, 0.62, 0.22, 0.86, 0.50); poly(d, [(0.58, 0.24), (0.74, 0.12), (0.90, 0.24)])                  # its tower
    rect(d, 0.22, 0.10, 0.25, 0.50); poly(d, [(0.25, 0.10), (0.48, 0.17), (0.25, 0.26)])                    # its flag
    return finish(cut(f, lambda m: (m.rectangle([0.40 * S, 0.60 * S, 0.56 * S, 0.86 * S], fill=255), m.rectangle([0.69 * S, 0.30 * S, 0.79 * S, 0.38 * S], fill=255))))


def scrapcamp():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.06, 0.86), (0.10, 0.52), (0.50, 0.42), (0.54, 0.86)]); poly(d, [(0.04, 0.52), (0.52, 0.38), (0.55, 0.45), (0.06, 0.59)])     # a tin lean-to
    d.pieslice([0.56 * S, 0.56 * S, 0.96 * S, 1.14 * S], 180, 360, fill=IVORY); rect(d, 0.76, 0.20, 0.79, 0.60)     # a barrel roof, a mast
    for r in (0.07, 0.13): d.arc([(0.775 - r) * S, (0.20 - r) * S, (0.775 + r) * S, (0.20 + r) * S], 300, 420, fill=IVORY, width=int(0.028 * S))
    return finish(cut(f, lambda m: (m.rectangle([0.24 * S, 0.62 * S, 0.38 * S, 0.86 * S], fill=255), m.rectangle([0.70 * S, 0.70 * S, 0.82 * S, 0.86 * S], fill=255))))


def petrol():
    f = canvas(); d = ImageDraw.Draw(f)
    d.rounded_rectangle([0.20 * S, 0.12 * S, 0.60 * S, 0.88 * S], radius=int(0.05 * S), fill=IVORY); rect(d, 0.14, 0.84, 0.66, 0.92)
    d.line([(0.60 * S, 0.42 * S), (0.70 * S, 0.46 * S), (0.70 * S, 0.74 * S)], fill=IVORY, width=int(0.045 * S))
    d.arc([0.70 * S, 0.66 * S, 0.84 * S, 0.80 * S], 0, 180, fill=IVORY, width=int(0.045 * S)); d.line([(0.82 * S, 0.73 * S), (0.82 * S, 0.30 * S), (0.70 * S, 0.18 * S)], fill=IVORY, width=int(0.045 * S))
    return finish(cut(f, lambda m: m.rectangle([0.27 * S, 0.20 * S, 0.53 * S, 0.40 * S], fill=255)))


def nest():
    f = canvas(); d = ImageDraw.Draw(f)
    for x, y, a in ((0.34, 0.44, 0.10), (0.66, 0.44, 0.10), (0.50, 0.36, 0.115)): ell(d, x - a, y - a * 1.45, x + a, y + a * 1.45)
    out = finish(f); f = canvas(); d = ImageDraw.Draw(f)
    d.pieslice([0.08 * S, 0.24 * S, 0.92 * S, 0.88 * S], 0, 180, fill=IVORY)
    for k in range(5): d.line([((0.12 + k * 0.17) * S, 0.53 * S), ((0.22 + k * 0.15) * S, 0.72 * S)], fill=INK, width=int(0.022 * S))
    for k in range(4): d.line([((0.28 + k * 0.17) * S, 0.55 * S), ((0.20 + k * 0.17) * S, 0.70 * S)], fill=INK, width=int(0.022 * S))
    out.alpha_composite(finish(f)); return out


def tarpit():
    f = canvas(); d = ImageDraw.Draw(f)
    ell(d, 0.06, 0.52, 0.94, 0.90); ell(d, 0.14, 0.57, 0.86, 0.85, INK)
    ell(d, 0.26, 0.60, 0.44, 0.76); ell(d, 0.54, 0.64, 0.66, 0.76)
    poly(d, [(0.40, 0.66), (0.44, 0.20), (0.52, 0.12), (0.58, 0.20), (0.52, 0.24), (0.50, 0.68)])            # a neck going under
    return finish(f)


def bones():
    f = canvas(); d = ImageDraw.Draw(f)
    ell(d, 0.10, 0.14, 0.62, 0.62); rect(d, 0.22, 0.52, 0.50, 0.74)                                         # a skull
    for k in range(4): d.arc([(0.44 + k * 0.10) * S, 0.36 * S, (0.80 + k * 0.10) * S, 1.16 * S], 180, 268, fill=IVORY, width=int(0.045 * S))   # its ribs
    return finish(cut(f, lambda m: (m.ellipse([0.18 * S, 0.30 * S, 0.33 * S, 0.46 * S], fill=255), m.ellipse([0.40 * S, 0.30 * S, 0.55 * S, 0.46 * S], fill=255), m.rectangle([0.30 * S, 0.64 * S, 0.325 * S, 0.74 * S], fill=255), m.rectangle([0.39 * S, 0.64 * S, 0.415 * S, 0.74 * S], fill=255))))


def grove():
    f = canvas(); d = ImageDraw.Draw(f)
    rect(d, 0.46, 0.40, 0.54, 0.90)
    for a in (-160, -130, -90, -50, -20):                                                                    # a tree fern's fronds
        x, y = 0.50 + 0.40 * math.cos(math.radians(a)), 0.42 + 0.34 * math.sin(math.radians(a)); nx, ny = -math.sin(math.radians(a)) * 0.055, math.cos(math.radians(a)) * 0.055
        poly(d, [(0.50, 0.42), ((0.5 + x) / 2 + nx, (0.42 + y) / 2 + ny), (x, y), ((0.5 + x) / 2 - nx, (0.42 + y) / 2 - ny)])
    rect(d, 0.24, 0.86, 0.76, 0.92); return finish(f)


def track():
    f = canvas(); d = ImageDraw.Draw(f)
    ell(d, 0.33, 0.52, 0.67, 0.88)                                                                           # a three-toed print
    for x, y, lx in ((0.18, 0.26, 0.36), (0.50, 0.08, 0.50), (0.82, 0.26, 0.64)): poly(d, [(x, y), (lx + 0.09, 0.60), (lx - 0.09, 0.60)])
    return finish(f)


def wreck():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.06, 0.70), (0.08, 0.50), (0.26, 0.46), (0.36, 0.28), (0.64, 0.28), (0.76, 0.46), (0.94, 0.52), (0.94, 0.70)])      # a car's shell
    ell(d, 0.16, 0.60, 0.36, 0.80); d.pieslice([0.66 * S, 0.62 * S, 0.86 * S, 0.82 * S], 0, 180, fill=IVORY)
    return finish(cut(f, lambda m: (m.polygon([(0.33 * S, 0.45 * S), (0.40 * S, 0.33 * S), (0.48 * S, 0.33 * S), (0.48 * S, 0.45 * S)], fill=255), m.polygon([(0.53 * S, 0.45 * S), (0.53 * S, 0.33 * S), (0.61 * S, 0.33 * S), (0.68 * S, 0.45 * S)], fill=255), m.ellipse([0.22 * S, 0.66 * S, 0.30 * S, 0.74 * S], fill=255))))


def wastehouse():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.16, 0.88), (0.16, 0.46), (0.10, 0.46), (0.42, 0.16), (0.52, 0.26), (0.47, 0.36), (0.58, 0.40), (0.55, 0.54), (0.70, 0.56), (0.74, 0.70), (0.84, 0.72), (0.84, 0.88)])     # half a house
    return finish(cut(f, lambda m: (m.rectangle([0.25 * S, 0.50 * S, 0.37 * S, 0.62 * S], fill=255), m.rectangle([0.50 * S, 0.66 * S, 0.62 * S, 0.88 * S], fill=255))))


def bunker():
    f = canvas(); d = ImageDraw.Draw(f)
    d.pieslice([0.06 * S, 0.30 * S, 0.94 * S, 1.34 * S], 180, 360, fill=IVORY); rect(d, 0.44, 0.12, 0.47, 0.36); rect(d, 0.41, 0.10, 0.50, 0.15)
    return finish(cut(f, lambda m: (m.rectangle([0.0, 0.88 * S, S, S], fill=255), m.rectangle([0.20 * S, 0.54 * S, 0.80 * S, 0.61 * S], fill=255), m.rectangle([0.42 * S, 0.68 * S, 0.58 * S, 0.88 * S], fill=255))))


def plane():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.12, 0.62), (0.16, 0.50), (0.72, 0.36), (0.90, 0.14), (0.96, 0.16), (0.88, 0.46), (0.20, 0.66)])     # a hull, nose down, its fin
    poly(d, [(0.40, 0.52), (0.58, 0.47), (0.74, 0.86), (0.64, 0.88)]); poly(d, [(0.42, 0.46), (0.36, 0.20), (0.44, 0.18), (0.56, 0.42)])
    rect(d, 0.06, 0.88, 0.94, 0.93); return finish(f)


def pole():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.44, 0.92), (0.50, 0.10), (0.57, 0.10), (0.53, 0.92)]); poly(d, [(0.18, 0.26), (0.84, 0.18), (0.85, 0.25), (0.19, 0.33)])
    for x, y in ((0.24, 0.20), (0.38, 0.18), (0.66, 0.145), (0.78, 0.13)): rect(d, x, y, x + 0.045, y + 0.09)
    d.arc([0.14 * S, -0.06 * S, 0.50 * S, 0.86 * S], 96, 172, fill=IVORY, width=int(0.022 * S)); rect(d, 0.30, 0.88, 0.70, 0.93)
    return finish(f)


def crack():
    f = canvas(); d = ImageDraw.Draw(f)
    poly(d, [(0.06, 0.40), (0.50, 0.18), (0.94, 0.40), (0.94, 0.64), (0.50, 0.88), (0.06, 0.64)])
    for pts in ([(0.50, 0.18), (0.44, 0.38), (0.56, 0.52), (0.48, 0.70), (0.50, 0.88)], [(0.06, 0.44), (0.26, 0.50), (0.44, 0.38)], [(0.94, 0.46), (0.74, 0.44), (0.56, 0.52)], [(0.26, 0.50), (0.28, 0.72)], [(0.74, 0.44), (0.76, 0.70)]):
        d.line([(x * S, y * S) for x, y in pts], fill=INK, width=int(0.04 * S))
    return finish(f)


PLACES33 = [("fort", fort), ("scrapcamp", scrapcamp), ("petrol", petrol), ("nest", nest), ("tarpit", tarpit), ("bones", bones), ("grove", grove), ("track", track), ("wreck", wreck),
            ("wastehouse", wastehouse), ("bunker", bunker), ("plane", plane), ("pole", pole), ("crack", crack)]


def select():
    f = canvas(); d = ImageDraw.Draw(f)
    d.ellipse([0.08 * S, 0.08 * S, 0.92 * S, 0.92 * S], outline=(250, 214, 120, 255), width=int(0.06 * S))
    return f.filter(ImageFilter.GaussianBlur(4)).resize((256, 256), Image.LANCZOS)


def fog():
    # a tiling cloud: a few octaves of smoothed noise, wrapped
    rng = np.random.default_rng(20261103); n = 512; acc = np.zeros((n, n))
    for o, amp in ((8, 1.0), (16, 0.5), (32, 0.25), (64, 0.12)):
        g = rng.random((o, o)); im = Image.fromarray((g * 255).astype(np.uint8)).resize((n, n), Image.BICUBIC)
        acc += amp * (np.array(im) / 255.0)
    acc = (acc - acc.min()) / (acc.max() - acc.min())
    rgb = np.stack([200 + acc * 40, 192 + acc * 38, 172 + acc * 34, 255 * np.ones_like(acc)], -1).clip(0, 255).astype(np.uint8)
    return Image.fromarray(rgb)


if __name__ == "__main__":
    out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "wild_symbols")
    os.makedirs(out, exist_ok=True)
    for name, fn in (("town", town), ("city", city), ("village", village), ("house", house), ("camp", camp), ("spawn", spawn), ("ruins", ruins),
                     ("ritual", ritual), ("cave", cave), ("lair", lair), ("farmstead", farmstead), ("horse", horse), ("lookout", lookout), ("waystone", waystone), ("villageforge", villageforge), ("villageholy", villageholy), ("villagearcane", villagearcane), ("villagewaste", villagewaste), ("select", select), ("fog", fog), *PLACES33):
        fn().save(os.path.join(out, f"wmap_{name}.png"))
    # a contact sheet to look at
    names = ["town", "city", "village", "house", "camp", "spawn", "ruins", "ritual", "cave", "lair", "farmstead", "horse", "lookout", "waystone", "villageforge", "villageholy", "villagearcane", "villagewaste"] + [n for n, _ in PLACES33]
    sheet = Image.new("RGBA", (256 * 8, 256 * 4), (120, 126, 110, 255))          # (8 x 4: thirty-two symbols)
    for i, n in enumerate(names): sheet.alpha_composite(Image.open(os.path.join(out, f"wmap_{n}.png")), ((i % 8) * 256, (i // 8) * 256))
    sheet.save(os.path.join(out, "_sheet.png"))
    print("WILDSYM", out, len(names) + 2)

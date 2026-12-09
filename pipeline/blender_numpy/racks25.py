"""racks25.py: the datacentres' racks modelled and textured by script (the user's list of 2026-12-07, docs/improvements25.txt, its plan
docs/improvements25_plan.md, PR 7: "create different meshes for the datacenter racks in blender, then texture them. look for examples for
what they should look like"). Six designs, each one mesh at the size of the rack it replaces (the Data_Center pack's SM_server, measured on
its asset's bounding box: 114.9 cm across its front (X) x 129.2 cm deep (Y) x 251.3 cm high, its front toward the mesh's +Y; 948 turns it
to the piece's +X), so that 971 can lay them through the same pieces' text:

    ServerA   a 42U compute rack: two top-of-rack switches, a horizontal cable manager, thirty 1U servers (small-form-factor drive bays,
              front vents, control panels) in two kinds, two 2U servers, blanking panels; the side channels behind air-dam fillers
    ServerB   a 42U GPU and 2U server rack: four 4U GPU servers (honeycomb intakes), 2U servers of 24 vertical 2.5" bays and of 12 3.5" bays
    Storage   a storage array: two 2U controllers (a status screen, a light bar), shelves of 24 2.5" trays and of 12 3.5" trays, three 4U
              dense drawers; every tray with its activity light
    Network   a network rack: a fibre panel, four groups of patch panel / 48-port switches / horizontal cable managers, two 7U chassis
              switches of line cards; vertical cable managers with fingers each side and managed patch-cord bundles from the ports into them
    Power     a modular UPS cabinet: a control panel with its touch screen, four 3U power modules, a bypass panel, eight battery drawers;
              a closed back with louvres and cable glands
    Cooling   an in-row cooling cabinet: a perforated front door with its fans seen through, a status screen; a perforated back

What the pictures and data sheets of real ones say (read for this script, written down here; no picture copied):
  - a rack unit (U) is 1.75 in (44.45 mm); 42U with 19 in equipment (482.6 mm across its ears, about 465 mm between the rails) is the most
    common rack; cabinets are 600, 700 or 800 mm wide, 1100 or 1200 mm deep and about 2000 mm high (Vertiv's DCE line; Lenovo's 42U
    1200 mm racks: 600 x 1200 mm). An 800 mm network cabinet keeps about 160 mm each side of the rails for vertical cable managers.
    The rack here is 115 x 129 x 251 cm, so it is drawn at 1.25 times a real rack (2010 mm -> 251 cm): a U is 5.556 cm, the 19 in face
    60.3 cm, the side channels 25 cm (an 880 mm-wide cabinet at that scale).
  - servers are hot-swap fronts: 1U and 2U fronts are mostly drive carriers (24 x 2.5" standing in a 2U, 12 x 3.5" in three rows of four),
    each carrier with a release latch and an activity light (green, flickering) and a status light; a control panel at one ear with the
    power button and its light, a health light and a blue locator ("ID") light; the ears carry pull handles. Fronts take the cold air:
    perforated or honeycomb grilles. The backs are the power supplies (two, side by side or stacked, each with its own fan grille, inlet
    and light), the network and management ports with link lights, PCIe slot covers. GPU servers are 4U with large honeycomb intakes.
  - empty units are closed with blanking panels so hot air does not come back round (hot aisle / cold aisle); the space beside the rails
    is closed with air-dam fillers in a server row.
  - a switch's front is its ports: 48 SFP or RJ45 in groups of six or twelve in two rows, uplinks (QSFP) at one end, a light per port
    (green link, amber or green flicker activity; Arista's 7010 front: port, system, fan and power-supply lights), the locator blue at the
    top right (NVIDIA's Cumulus guideline). Patch panels are 24 RJ45 in groups of six with numbers; between them horizontal cable managers
    (finger ducts or brushes) take the patch cords to vertical managers with fingers at the sides, in colour-coded, strapped bundles.
    Chassis switches stack line cards of many QSFP ports over fan trays and power supplies.
  - the back carries vertical (zero-U) PDUs in the side channels, each with a row of C13 / C19 outlets and a small display; every
    machine's power cords go to them.
  - in-row coolers are full-height cabinets (APC InRow DX 300 mm: 1991 x 300 x 1095 mm; Airedale InRak 1995 x 300 x 1120 mm) with
    perforated doors front and back, fans blowing into the cold aisle, a display; modular UPS and battery cabinets take power modules and
    battery drawers from the front (APC Galaxy VM, Schneider Galaxy VS, Delta DPH: battery strings in drawers, front access).

Each design: material slot 0 "Rack25_Body" (one texture atlas: T_Rack25_Base, sRGB colour; T_Rack25_Mask, linear: R occlusion, G roughness,
B metallic), slot 1 "Rack25_LED" (every light a small quad of its own just before its socket; its UVs all on one cell of a 256 x 256 grid:
the light's colour floor(u * 4): 0 green, 1 amber, 2 blue, 3 white; its unit number floor(u * 256) + 256 floor(v * 256); v < 0.5 lit steady,
v >= 0.5 blinking: 971's M_RackLed25 lights them by the material's time and the instance's random, no tick). The back: power supplies,
fans, the PDUs and the cords to them, bundles in the side channels. Low-poly (2 to 6 thousand triangles: hundreds of instances).

Run:  blender -b -P pipeline/blender_numpy/racks25.py -- <out_dir> [Design ...] [--render <picture_dir>]
  out_dir: claude_ue5/SourceArt/list25/racks25 (ignored: <Design>.fbx in centimetres with Unreal's axes, T_Rack25_Base.png, T_Rack25_Mask.png);
  the measures go to racks25.json beside it (out_dir's parent: SourceArt/list25/racks25.json, committed).
  --render: front, side, back, three-quarter and close-up pictures of each design and a lineup (Workbench, the atlas on the faces)."""
import bpy, bmesh, math, os, sys, json
import numpy as np
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = os.path.abspath(argv[0] if argv else "racks25")
PV = None
if "--render" in argv:
    PV = os.path.abspath(argv[argv.index("--render") + 1])
ONLY = [a for a in argv[1:] if not a.startswith("--") and (PV is None or os.path.abspath(a) != PV)]
os.makedirs(OUT, exist_ok=True)
if PV: os.makedirs(PV, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
SCN = bpy.context.scene
SCN.unit_settings.scale_length = 0.01          # (one Blender unit a centimetre: the FBX is in centimetres)

# ------------------------------------------------------------------------------------------------ the rack's measures (Blender: x across,
# -y the front (Unreal's +Y), z up; centimetres)
XW, DY, HT = 57.44, 64.585, 251.3              # (SM_server's bounding box: x +-57.44, y -64.58..64.59, z -0.12..251.19)
SIDE = 55.0                                    # (the side panels from 55 to 57.44)
Z0 = 6.0                                       # (the plinth's top: the first U)
S = 1.25                                       # (the rack drawn at 1.25 times a real one)
U = 4.445 * S                                  # (a U: 5.556 cm)
ZTOP = Z0 + 42 * U                             # (239.36)
ZCAP = 245.0
F19 = 48.26 * S / 2                            # (the 19 in face: +-30.16)
FW = SIDE - 0.1                                # (a full-width module's half width)
GAP = 0.1
Y_FACE = -DY + 6.0                             # (the front rails' plane)
Y_BACK = DY - 8.0                              # (the machines' backs)

# ------------------------------------------------------------------------------------------------ the atlas
A = 4096
PAD = 4
BASE = np.zeros((A, A, 3), np.float32)
MASK = np.zeros((A, A, 3), np.float32); MASK[..., 0] = 1.0; MASK[..., 1] = 0.55
PXCM = 1024 / (2 * F19)                        # (a 19 in face 1024 px across)

# (materials of a drawing: roughness, metallic, occlusion)
PAINT = (0.48, 0.55, 1.0); PLAST = (0.62, 0.0, 1.0); METAL = (0.30, 0.90, 1.0); HOLEM = (0.95, 0.0, 0.25); RUBBER = (0.85, 0.0, 1.0)
GLASS = (0.12, 0.0, 1.0)
BLK = (0.045, 0.047, 0.052); DGR = (0.12, 0.125, 0.135); MGR = (0.26, 0.27, 0.28); SIL = (0.58, 0.59, 0.61); LGR = (0.74, 0.75, 0.76)
HOLE = (0.012, 0.012, 0.014); WHITE = (0.86, 0.86, 0.84); BLUEG = (0.20, 0.24, 0.30); YEL = (0.86, 0.70, 0.12); RED = (0.70, 0.08, 0.06)
AQUA = (0.22, 0.70, 0.74); CREAM = (0.80, 0.78, 0.72)
LEDDIM = {0: (0.05, 0.16, 0.06), 1: (0.18, 0.11, 0.02), 2: (0.04, 0.07, 0.18), 3: (0.16, 0.16, 0.16)}
LEDCOL = {0: (0.15, 1.0, 0.25), 1: (1.0, 0.55, 0.05), 2: (0.15, 0.45, 1.0), 3: (0.92, 0.95, 1.0)}
G_, AM, BL, WH = 0, 1, 2, 3
STEADY, BLINK = 0, 1


class Tile:
    """a region of the atlas, drawn in centimetres of the face it covers (x right, y down from its top)"""
    def __init__(s, name, wc, hc, pxcm=PXCM):
        s.name, s.wc, s.hc = name, wc, hc
        s.w = max(8, int(round(wc * pxcm))); s.h = max(8, int(round(hc * pxcm)))
        s.x = s.y = None; s.leds = []

    def px(s, x, y):
        return s.x + x * s.w / s.wc, s.y + y * s.h / s.hc

    def box(s, x0, y0, x1, y1):
        a, b = s.px(x0, y0); c, d = s.px(x1, y1)
        j0, j1 = int(round(min(a, c))), int(round(max(a, c))); i0, i1 = int(round(min(b, d))), int(round(max(b, d)))
        j0, j1 = max(j0, s.x), min(j1, s.x + s.w); i0, i1 = max(i0, s.y), min(i1, s.y + s.h)
        if j1 <= j0: j1 = min(j0 + 1, s.x + s.w)
        if i1 <= i0: i1 = min(i0 + 1, s.y + s.h)
        return i0, i1, j0, j1

    def rect(s, x0, y0, x1, y1, col, mt=PAINT):
        i0, i1, j0, j1 = s.box(x0, y0, x1, y1)
        BASE[i0:i1, j0:j1] = col; MASK[i0:i1, j0:j1] = (mt[2], mt[0], mt[1])

    def fill(s, col, mt=PAINT): s.rect(0, 0, s.wc, s.hc, col, mt)

    def relief(s, x0, y0, x1, y1, k=0.35):
        """a raised edge: the top and left a pixel or two lighter, the bottom and right darker"""
        i0, i1, j0, j1 = s.box(x0, y0, x1, y1)
        t = 2 if (i1 - i0) > 12 and (j1 - j0) > 12 else 1
        BASE[i0:i0 + t, j0:j1] = np.minimum(BASE[i0:i0 + t, j0:j1] * (1 + k) + 0.04, 1.0)
        BASE[i0:i1, j0:j0 + t] = np.minimum(BASE[i0:i1, j0:j0 + t] * (1 + k) + 0.03, 1.0)
        BASE[i1 - t:i1, j0:j1] *= (1 - k); BASE[i0:i1, j1 - t:j1] *= (1 - k)

    def grid(s, x0, y0, x1, y1):
        i0, i1, j0, j1 = s.box(x0, y0, x1, y1)
        ys = (np.arange(i0, i1) + 0.5 - s.y) * s.hc / s.h; xs = (np.arange(j0, j1) + 0.5 - s.x) * s.wc / s.w
        X, Y = np.meshgrid(xs, ys)
        return (i0, i1, j0, j1), X, Y

    def holes(s, x0, y0, x1, y1, pitch, rad, col=HOLE, hexa=True, mt=HOLEM, invert=False):
        """round holes (hexagonal rows) in a region; invert: paint col on the metal between them instead (a door over what is behind)"""
        (i0, i1, j0, j1), X, Y = s.grid(x0, y0, x1, y1)
        rh = pitch * (0.866 if hexa else 1.0)
        row = np.floor((Y - y0) / rh)
        off = np.where(row % 2 == 1, pitch / 2, 0.0) if hexa else 0.0
        dx = np.mod(X - x0 + off, pitch) - pitch / 2; dy = np.mod(Y - y0, rh) - rh / 2
        m = dx * dx + dy * dy < rad * rad
        if invert: m = ~m
        BASE[i0:i1, j0:j1][m] = col; MASK[i0:i1, j0:j1][m] = (mt[2], mt[0], mt[1])

    def slots(s, x0, y0, x1, y1, pitch, frac, col=HOLE, vertical=True, mt=HOLEM):
        (i0, i1, j0, j1), X, Y = s.grid(x0, y0, x1, y1)
        q = np.mod((X - x0) if vertical else (Y - y0), pitch) < pitch * frac
        BASE[i0:i1, j0:j1][q] = col; MASK[i0:i1, j0:j1][q] = (mt[2], mt[0], mt[1])

    def disc(s, cx, cy, r, col, mt=PAINT, r_in=0.0):
        (i0, i1, j0, j1), X, Y = s.grid(cx - r, cy - r, cx + r, cy + r)
        d = (X - cx) ** 2 + (Y - cy) ** 2
        m = (d < r * r) & (d >= r_in * r_in)
        BASE[i0:i1, j0:j1][m] = col; MASK[i0:i1, j0:j1][m] = (mt[2], mt[0], mt[1])

    def fan(s, cx, cy, r, blade=MGR, back=HOLE):
        """a fan seen through its guard: dark, seven curved blades, a hub, the guard's rings"""
        (i0, i1, j0, j1), X, Y = s.grid(cx - r, cy - r, cx + r, cy + r)
        dx, dy = X - cx, Y - cy; d = np.sqrt(dx * dx + dy * dy); a = np.arctan2(dy, dx)
        inside = d < r
        bl = (np.mod(a + d / r * 1.1, 2 * np.pi / 7) < 0.55) & (d > r * 0.28) & inside
        reg = BASE[i0:i1, j0:j1]; mk = MASK[i0:i1, j0:j1]
        reg[inside] = back; mk[inside] = (HOLEM[2], HOLEM[0], HOLEM[1])
        reg[bl] = blade; mk[bl] = (0.8, 0.6, 0.0)
        hub = d < r * 0.28; reg[hub] = (0.09, 0.09, 0.10); mk[hub] = (1.0, 0.6, 0.0)
        ring = inside & ((np.abs(d - r * 0.55) < r * 0.03) | (np.abs(d - r * 0.85) < r * 0.03) | (np.abs(d - r * 0.98) < r * 0.025))
        reg[ring] = SIL; mk[ring] = (1.0, METAL[0], METAL[1])

    def led(s, x, y, w, h, col, mode):
        """a light: its socket drawn (dark, its lens dim), the light itself a quad of the LED slot over it (s.leds)"""
        s.rect(x - 0.06, y - 0.06, x + w + 0.06, y + h + 0.06, HOLE, HOLEM)
        s.rect(x, y, x + w, y + h, LEDDIM[col], GLASS)
        s.leds.append((x, y, w, h, col, mode))


TILES = {}


def tile(name, wc, hc, pxcm=PXCM, fn=None):
    t = Tile(name, wc, hc, pxcm); t.fn = fn; TILES[name] = t
    return t


def swatch(name, col, mt=PAINT):
    t = tile("sw_" + name, 1.0, 1.0, 16.0)
    t.fn = lambda t, c=col, m=mt: t.fill(c, m)
    return t


# ------------------------------------------------------------------------------------------------ small parts
def ears(t, col=BLK, handles=True):
    for x0 in (0.0, t.wc - 2.6):
        t.rect(x0, 0, x0 + 2.6, t.hc, col); t.relief(x0, 0, x0 + 2.6, t.hc)
        if handles:
            h0, h1 = 0.55, t.hc - 0.55
            t.rect(x0 + 0.55, h0, x0 + 2.05, h1, MGR, METAL); t.rect(x0 + 0.9, h0 + 0.45, x0 + 1.7, h1 - 0.45, HOLE, HOLEM)
            t.relief(x0 + 0.55, h0, x0 + 2.05, h1)
        for yy in (0.35, t.hc - 0.75):
            t.disc(x0 + 1.3, yy + 0.2, 0.18, SIL, METAL)


def rj45(t, x, y, boot=None):
    t.rect(x, y, x + 1.45, y + 1.2, SIL, METAL); t.rect(x + 0.1, y + 0.1, x + 1.35, y + 1.1, HOLE, HOLEM)
    t.rect(x + 0.5, y + 0.9, x + 0.95, y + 1.1, (0.03, 0.03, 0.035), HOLEM)
    if boot: t.rect(x + 0.2, y + 0.2, x + 1.25, y + 0.8, boot, PLAST)


def sfp(t, x, y, w=1.6, h=1.0):
    t.rect(x, y, x + w, y + h, SIL, METAL); t.rect(x + 0.1, y + 0.12, x + w - 0.1, y + h - 0.12, HOLE, HOLEM)


def usb(t, x, y):
    t.rect(x, y, x + 1.5, y + 0.6, SIL, METAL); t.rect(x + 0.15, y + 0.15, x + 1.35, y + 0.45, (0.08, 0.15, 0.45), PLAST)


def sff_vertical(t, x, y, w, h, carrier=BLK, latch=SIL, two=False):
    """a 2.5 in carrier standing: its grille, its latch below, its activity light at the top"""
    t.rect(x, y, x + w, y + h, carrier, PLAST); t.relief(x, y, x + w, y + h)
    t.holes(x + 0.25, y + 1.1, x + w - 0.25, y + h * 0.55, 0.32, 0.11)
    t.rect(x + 0.2, y + h - 2.4, x + w - 0.2, y + h - 0.5, latch, METAL); t.relief(x + 0.2, y + h - 2.4, x + w - 0.2, y + h - 0.5)
    t.led(x + 0.3, y + 0.35, 0.45, 0.3, G_, BLINK)
    if two: t.led(x + w - 0.75, y + 0.35, 0.45, 0.3, BL, STEADY)


def sff_flat(t, x, y, w, h, carrier=BLK):
    """a 2.5 in carrier lying: grille, latch at the right, light at the left"""
    t.rect(x, y, x + w, y + h, carrier, PLAST); t.relief(x, y, x + w, y + h)
    t.holes(x + 1.0, y + 0.25, x + w * 0.62, y + h - 0.25, 0.3, 0.1)
    t.rect(x + w * 0.66, y + 0.2, x + w - 0.2, y + h - 0.2, SIL, METAL); t.relief(x + w * 0.66, y + 0.2, x + w - 0.2, y + h - 0.2)
    t.led(x + 0.25, y + h / 2 - 0.15, 0.45, 0.3, G_, BLINK)


def lff(t, x, y, w, h, carrier=MGR):
    """a 3.5 in carrier: a mesh front, a handle bar, its light"""
    t.rect(x, y, x + w, y + h, carrier, PLAST); t.relief(x, y, x + w, y + h)
    t.holes(x + 0.4, y + 0.35, x + w * 0.68, y + h - 0.35, 0.36, 0.13)
    t.rect(x + w * 0.71, y + 0.4, x + w - 0.9, y + h - 0.4, SIL, METAL); t.relief(x + w * 0.71, y + 0.4, x + w - 0.9, y + h - 0.4)
    t.led(x + w - 0.7, y + 0.4, 0.4, 0.35, G_, BLINK)


def control(t, x, y, ledcol=((G_, STEADY), (G_, STEADY), (BL, STEADY))):
    """a control panel's column: the power button, its lights"""
    t.disc(x + 0.55, y + 0.55, 0.5, MGR, METAL); t.disc(x + 0.55, y + 0.55, 0.32, (0.06, 0.06, 0.07), PLAST)
    for k, (c, m) in enumerate(ledcol):
        t.led(x + 0.3, y + 1.45 + k * 0.75, 0.5, 0.35, c, m)


def psu(t, x, y, w, h, vert=False):
    """a hot-swap power supply's back: its fan grille, inlet, handle, light"""
    t.rect(x, y, x + w, y + h, DGR, PAINT); t.relief(x, y, x + w, y + h)
    if not vert:
        t.holes(x + 0.3, y + 0.3, x + w * 0.45, y + h - 0.3, 0.4, 0.15)
        t.rect(x + w * 0.5, y + h * 0.2, x + w * 0.75, y + h * 0.8, HOLE, HOLEM)
        for k in range(3): t.rect(x + w * 0.54 + k * w * 0.06, y + h * 0.4, x + w * 0.57 + k * w * 0.06, y + h * 0.6, SIL, METAL)
        t.rect(x + w * 0.8, y + 0.3, x + w - 0.3, y + h - 0.3, SIL, METAL)
        t.led(x + w * 0.46, y + 0.3, 0.4, 0.3, G_, STEADY)
    else:
        t.holes(x + 0.3, y + 0.3, x + w - 0.3, y + h * 0.45, 0.4, 0.15)
        t.rect(x + w * 0.25, y + h * 0.5, x + w * 0.75, y + h * 0.72, HOLE, HOLEM)
        t.rect(x + 0.4, y + h * 0.8, x + w - 0.4, y + h - 0.3, SIL, METAL)
        t.led(x + 0.3, y + h * 0.48, 0.4, 0.3, G_, STEADY)


def label(t, x, y, w, h): t.rect(x, y, x + w, y + h, WHITE, PLAST)


# ------------------------------------------------------------------------------------------------ the machines' fronts and backs
HC = {n: n * U - GAP for n in (1, 2, 3, 4, 7)}
W19 = 2 * F19
WFULL = 2 * FW


def f_srv1a(t):
    t.fill(DGR); ears(t)
    t.holes(3.0, 0.45, 11.6, t.hc - 0.45, 0.42, 0.15); label(t, 3.1, 0.12, 6.5, 0.3)
    for k in range(8):
        x = 12.0 + k * 5.4
        sff_flat(t, x, 0.45, 5.25, 2.15); sff_flat(t, x, 2.85, 5.25, 2.15)
    control(t, 55.4, 0.3, ((G_, STEADY), (G_, STEADY), (BL, STEADY)))


def f_srv1b(t):
    t.fill((0.08, 0.085, 0.09)); ears(t)
    for k in range(4): lff(t, 3.2 + k * 12.9, 1.0, 12.7, 3.3)
    t.rect(55.0, 0.4, 57.6, t.hc - 0.4, DGR); usb(t, 55.6, 3.9)
    t.led(55.4, 0.7, 0.45, 0.3, G_, STEADY); t.led(56.3, 0.7, 0.45, 0.3, G_, BLINK); t.led(55.4, 1.6, 0.45, 0.3, BL, STEADY)
    t.disc(56.6, 2.7, 0.45, MGR, METAL)


def f_srv2a(t):
    t.fill(DGR); ears(t)
    for k in range(24): sff_vertical(t, 3.9 + k * 1.95, 0.7, 1.85, t.hc - 1.4)
    t.rect(50.9, 0.5, 57.5, t.hc - 0.5, (0.08, 0.085, 0.09)); t.relief(50.9, 0.5, 57.5, t.hc - 0.5)
    control(t, 51.3, 0.9, ((G_, STEADY), (G_, STEADY), (BL, STEADY), (G_, BLINK), (G_, BLINK)))
    t.rect(53.2, 1.2, 57.0, 2.4, (0.10, 0.16, 0.42), PLAST); usb(t, 53.4, 3.2); usb(t, 55.3, 3.2)
    t.holes(52.9, 4.6, 57.2, t.hc - 0.9, 0.42, 0.15); label(t, 53.0, t.hc - 0.8, 3.0, 0.25)


def f_srv2b(t):
    t.fill(BLK); ears(t)
    for r in range(3):
        for k in range(4): lff(t, 3.0 + k * 12.95, 0.5 + r * 3.45, 12.75, 3.3, carrier=(0.30, 0.31, 0.32))
    t.rect(54.9, 0.4, 57.6, t.hc - 0.4, DGR)
    for k, (c, m) in enumerate(((G_, STEADY), (G_, STEADY), (BL, STEADY), (G_, BLINK))): t.led(55.6, 0.9 + k * 1.0, 0.5, 0.35, c, m)
    t.disc(56.2, 6.0, 0.55, MGR, METAL); usb(t, 55.4, 8.0)


def f_gpu4u(t):
    t.fill(DGR); ears(t)
    t.rect(2.9, 0.6, 57.4, 14.6, (0.30, 0.31, 0.32), METAL); t.holes(3.2, 0.9, 57.1, 14.3, 0.62, 0.27)
    for c in range(4): t.rect(2.9 + c * 13.6, 0.6, 3.2 + c * 13.6, 14.6, DGR)
    for r in range(2):
        for k in range(7): sff_flat(t, 3.0 + k * 6.85, 15.2 + r * 2.85, 6.7, 2.6)
    t.rect(51.2, 15.2, 57.4, 21.5, (0.08, 0.085, 0.09)); t.relief(51.2, 15.2, 57.4, 21.5)
    control(t, 51.6, 15.5, ((G_, STEADY), (BL, STEADY), (G_, BLINK), (G_, BLINK)))
    usb(t, 53.6, 16.0); usb(t, 53.6, 17.2); label(t, 53.5, 19.8, 3.2, 0.5)


def f_blank(t):
    t.fill((0.035, 0.037, 0.04), PAINT); ears(t, (0.035, 0.037, 0.04), handles=False)
    t.relief(0, 0, t.wc, t.hc, 0.25)
    if t.hc > 8:
        t.slots(5.0, t.hc / 2 - 0.15, t.wc - 5.0, t.hc / 2 + 0.15, 1.0, 1.0, (0.05, 0.052, 0.056), vertical=False, mt=PAINT)


def f_tor(t):
    t.fill(BLK); ears(t, handles=False)
    for k in range(24):
        x = 3.4 + k * 1.68
        sfp(t, x, 0.55, 1.55, 1.05); sfp(t, x, 3.85, 1.55, 1.05)
        t.led(x + 0.2, 1.85, 0.5, 0.22, G_, BLINK); t.led(x + 0.85, 3.3, 0.5, 0.22, G_, BLINK)
    for k in range(4):
        x = 44.5 + k * 2.85
        sfp(t, x, 0.55, 2.6, 1.05); sfp(t, x, 3.85, 2.6, 1.05)
        t.led(x + 0.3, 1.85, 0.7, 0.22, G_, BLINK); t.led(x + 1.5, 3.3, 0.7, 0.22, G_, BLINK)
    t.led(56.4, 0.5, 0.5, 0.3, BL, STEADY)
    for k in range(3): t.led(56.4, 1.4 + k * 0.85, 0.5, 0.3, G_, STEADY)


def f_sw48(t):
    t.fill(BLUEG); ears(t, BLUEG, handles=False)
    for gq in range(4):
        x0 = 3.4 + gq * 10.4
        label(t, x0, 0.25, 9.5, 0.22)
        for k in range(6):
            x = x0 + k * 1.6
            for yy, top in ((1.0, True), (2.9, False)):
                rj45(t, x, yy, boot=None)
                t.led(x + 0.15 if top else x + 0.85, yy + 0.12, 0.45, 0.22, G_ if (k + gq) % 3 else AM, BLINK)
    for k in range(2):
        for yy in (1.0, 2.9): sfp(t, 45.6 + k * 2.0, yy, 1.75, 1.1); t.led(45.75 + k * 2.0, yy + 1.15, 0.5, 0.2, G_, BLINK)
    rj45(t, 50.2, 1.0); t.rect(50.25, 1.05, 51.6, 2.15, (0.1, 0.3, 0.6), PLAST); rj45(t, 50.2, 2.9)
    for k, (c, m) in enumerate(((G_, STEADY), (G_, STEADY), (G_, STEADY), (G_, BLINK))): t.led(52.6 + (k % 2) * 1.6, 1.2 + (k // 2) * 1.5, 0.55, 0.32, c, m)
    t.led(56.3, 0.5, 0.5, 0.3, BL, STEADY)


CABLE = {"blue": (0.10, 0.32, 0.78), "yellow": (0.90, 0.74, 0.08), "red": (0.75, 0.10, 0.08), "green": (0.12, 0.55, 0.20),
         "black": (0.05, 0.05, 0.06), "grey": (0.55, 0.56, 0.58), "orange": (0.92, 0.45, 0.08), "aqua": (0.22, 0.72, 0.76),
         "white": (0.85, 0.85, 0.83), "purple": (0.42, 0.22, 0.60)}


def f_patch(t):
    t.fill(BLK); ears(t, handles=False)
    boots = ["blue", "blue", "yellow", "blue", "grey", "blue"]
    for gq in range(4):
        x0 = 6.6 + gq * 12.3
        t.rect(x0 - 0.3, 0.6, x0 + 9.95, 1.35, WHITE, PLAST)
        for k in range(6):
            x = x0 + k * 1.65
            t.rect(x + 0.45, 0.8, x + 1.0, 1.15, (0.12, 0.12, 0.12), PLAST)
            rj45(t, x, 2.0, boot=CABLE[boots[(k + gq) % 6]])
    t.rect(3.2, 3.6, 57.1, 4.6, (0.07, 0.07, 0.075)); t.relief(3.2, 3.6, 57.1, 4.6)


def f_hcm(t):
    t.fill(BLK); ears(t, handles=False)
    t.slots(3.4, 0.55, t.wc - 3.4, t.hc - 0.55, 2.6, 0.55, (0.015, 0.015, 0.017))
    t.relief(3.0, 0.4, t.wc - 3.0, t.hc - 0.4)


def f_fiber(t):
    t.fill(DGR); ears(t, handles=False)
    for c in range(3):
        x0 = 4.0 + c * 17.6
        t.rect(x0, 0.6, x0 + 15.5, t.hc - 0.6, BLK); t.relief(x0, 0.6, x0 + 15.5, t.hc - 0.6); label(t, x0 + 0.3, 0.75, 4.0, 0.35)
        for r in range(2):
            for k in range(6):
                x = x0 + 0.6 + k * 2.45; y = 1.55 + r * 1.75
                t.rect(x, y, x + 2.1, y + 1.2, AQUA, PLAST); t.rect(x + 0.25, y + 0.3, x + 0.9, y + 0.9, HOLE, HOLEM); t.rect(x + 1.2, y + 0.3, x + 1.85, y + 0.9, HOLE, HOLEM)


def f_chassis(t):
    t.fill(BLK); ears(t)
    t.rect(3.0, 0.4, 57.3, 3.5, (0.28, 0.29, 0.30), METAL); t.holes(3.3, 0.6, 57.0, 3.3, 0.5, 0.2)
    for c in range(6):
        y = 3.9 + c * 5.2
        t.rect(3.0, y, 57.3, y + 4.95, DGR); t.relief(3.0, y, 57.3, y + 4.95)
        t.rect(3.2, y + 0.4, 4.6, y + 4.55, SIL, METAL); t.rect(55.7, y + 0.4, 57.1, y + 4.55, SIL, METAL)
        for k in range(18):
            x = 5.2 + k * 2.5
            sfp(t, x, y + 0.75, 2.3, 1.05); sfp(t, x, y + 2.95, 2.3, 1.05)
            t.led(x + 0.3, y + 2.05, 0.55, 0.22, G_, BLINK); t.led(x + 1.35, y + 2.05, 0.55, 0.22, G_ if k % 5 else AM, BLINK)
        t.led(51.0, y + 0.8, 0.55, 0.35, G_, STEADY); t.led(51.0, y + 1.7, 0.55, 0.35, G_, STEADY); label(t, 50.6, y + 3.0, 4.6, 0.6)
    for k in range(4):
        x = 3.2 + k * 13.55
        psu(t, x, 35.4, 13.2, 3.1)


def f_ctrl(t):
    t.fill(LGR, PLAST); ears(t, LGR)
    t.rect(3.0, 0.7, 42.0, 8.6, (0.32, 0.33, 0.34), METAL); t.holes(3.3, 1.0, 41.7, 8.3, 0.55, 0.22)
    t.relief(3.0, 0.7, 42.0, 8.6)
    for k in range(10): t.led(3.5 + k * 3.85, 9.35, 3.2, 0.42, BL, BLINK)
    t.rect(43.5, 1.0, 56.6, 6.4, (0.05, 0.05, 0.06), PLAST); t.led(44.0, 1.5, 12.1, 4.4, BL, STEADY)
    for k, (c, m) in enumerate(((G_, STEADY), (G_, BLINK), (AM, STEADY), (BL, STEADY))): t.led(44.0 + k * 3.2, 7.4, 0.6, 0.4, c, m)
    label(t, 44.0, 9.0, 6.0, 0.6)


def f_stor24(t):
    t.fill((0.55, 0.56, 0.57), PLAST); ears(t, (0.55, 0.56, 0.57))
    for k in range(24): sff_vertical(t, 3.9 + k * 1.95, 0.6, 1.85, t.hc - 1.2, carrier=(0.20, 0.21, 0.22), latch=(0.15, 0.32, 0.62), two=True)
    t.rect(50.9, 0.5, 57.5, t.hc - 0.5, (0.42, 0.43, 0.44), PLAST)
    for k, (c, m) in enumerate(((G_, STEADY), (BL, STEADY), (G_, BLINK))): t.led(51.6, 1.0 + k * 1.0, 0.55, 0.35, c, m)
    label(t, 51.6, 5.0, 5.0, 2.4)


def f_stor12(t):
    t.fill((0.55, 0.56, 0.57), PLAST); ears(t, (0.55, 0.56, 0.57))
    for r in range(3):
        for k in range(4): lff(t, 3.0 + k * 12.95, 0.5 + r * 3.45, 12.75, 3.3, carrier=(0.22, 0.23, 0.24))
    t.rect(54.9, 0.4, 57.6, t.hc - 0.4, (0.42, 0.43, 0.44), PLAST)
    for k, (c, m) in enumerate(((G_, STEADY), (BL, STEADY), (G_, BLINK))): t.led(55.6, 0.9 + k * 1.0, 0.5, 0.35, c, m)


def f_stor4u(t):
    t.fill((0.48, 0.49, 0.50), PLAST); ears(t, (0.48, 0.49, 0.50))
    for d in range(2):
        y = 0.4 + d * 10.9
        t.rect(3.0, y, 57.3, y + 10.5, (0.16, 0.165, 0.17)); t.relief(3.0, y, 57.3, y + 10.5)
        t.rect(3.4, y + 0.5, 56.9, y + 6.6, (0.30, 0.31, 0.32), METAL); t.holes(3.6, y + 0.7, 56.7, y + 6.4, 0.5, 0.2)
        t.rect(14.0, y + 7.4, 46.0, y + 8.9, SIL, METAL); t.relief(14.0, y + 7.4, 46.0, y + 8.9)
        for k in range(5): t.led(48.0 + k * 1.75, y + 7.6, 1.3, 0.45, G_ if k < 4 else BL, BLINK if k < 4 else STEADY)
        label(t, 4.0, y + 7.5, 8.0, 1.2)


def f_ups_ctrl(t):
    t.fill(LGR, PLAST); t.rect(0, 0, t.wc, 1.2, (0.12, 0.12, 0.13)); t.rect(0, t.hc - 1.2, t.wc, t.hc, (0.12, 0.12, 0.13))
    t.slots(4.0, 2.5, 34.0, 14.0, 1.2, 0.45, (0.10, 0.10, 0.11))
    t.slots(76.0, 2.5, 106.0, 14.0, 1.2, 0.45, (0.10, 0.10, 0.11))
    t.rect(40.0, 2.4, 70.0, 14.2, (0.05, 0.05, 0.055), PLAST); t.relief(40.0, 2.4, 70.0, 14.2)
    t.led(41.3, 3.6, 27.4, 9.4, BL, STEADY)
    for k, (c, m) in enumerate(((G_, STEADY), (G_, STEADY), (AM, BLINK), (G_, BLINK))): t.led(71.5 + k * 1.1, 3.5, 0.6, 0.6, c, m)
    t.disc(73.0, 11.0, 1.5, RED, PLAST); t.disc(73.0, 11.0, 2.0, YEL, PLAST, r_in=1.55)


def f_ups_pm(t):
    t.fill(LGR, PLAST); t.relief(0.3, 0.2, t.wc - 0.3, t.hc - 0.2)
    for x0 in (5.0, 66.0):
        t.rect(x0, 1.2, x0 + 38.8, t.hc - 1.2, (0.36, 0.37, 0.38), METAL); t.holes(x0 + 0.3, 1.5, x0 + 38.5, t.hc - 1.5, 0.6, 0.25)
    for x0 in (1.0, t.wc - 3.3):
        t.rect(x0, 3.0, x0 + 2.3, t.hc - 3.0, SIL, METAL); t.relief(x0, 3.0, x0 + 2.3, t.hc - 3.0)
    t.rect(46.0, 2.0, 63.8, 8.0, WHITE, PLAST); t.rect(46.5, 2.6, 56.0, 3.3, MGR, PLAST)
    for k, (c, m) in enumerate(((G_, STEADY), (G_, BLINK), (AM, STEADY))): t.led(47.0 + k * 5.6, 10.5, 1.0, 0.7, c, m)


def f_ups_byp(t):
    t.fill((0.30, 0.31, 0.32), PLAST); t.relief(0.3, 0.2, t.wc - 0.3, t.hc - 0.2)
    for k in range(4):
        cx = 18.0 + k * 22.0
        t.disc(cx, 7.5, 3.4, (0.08, 0.08, 0.09), PLAST); t.rect(cx - 0.45, 4.3, cx + 0.45, 7.6, YEL, PLAST); label(t, cx - 3.0, 12.4, 6.0, 1.2)
    for k in range(3): t.led(100.0, 3.0 + k * 1.6, 1.0, 0.7, G_ if k < 2 else AM, STEADY if k < 2 else BLINK)


def f_ups_batt(t):
    t.fill((0.10, 0.105, 0.11)); t.relief(0.3, 0.2, t.wc - 0.3, t.hc - 0.2)
    for x0 in (8.0, t.wc - 22.0):
        t.rect(x0, 6.5, x0 + 14.0, 9.5, SIL, METAL); t.relief(x0, 6.5, x0 + 14.0, 9.5); t.rect(x0 + 1.0, 7.3, x0 + 13.0, 8.7, (0.04, 0.04, 0.045))
    t.slots(30.0, 2.0, 80.0, 4.5, 1.0, 0.5)
    t.rect(46.0, 9.5, 62.0, 13.5, YEL, PLAST); t.rect(46.6, 10.1, 49.6, 12.9, (0.05, 0.05, 0.05), PLAST)
    t.led(100.5, 2.0, 1.0, 0.7, G_, STEADY); t.disc(4.0, t.hc / 2, 0.9, SIL, METAL)


def f_void(t):
    t.fill((0.018, 0.018, 0.02), HOLEM)
    t.slots(0.0, 0.0, t.wc, t.hc, t.wc / 2 - 0.2, 0.03, (0.06, 0.06, 0.065), mt=PAINT)


def b_srv1u(t):
    t.fill(DGR)
    psu(t, 0.4, 0.3, 8.6, t.hc - 0.6); psu(t, 9.2, 0.3, 8.6, t.hc - 0.6)
    t.holes(18.2, 0.4, 22.0, t.hc - 0.4, 0.4, 0.15)
    for k in range(4):
        rj45(t, 22.4 + k * 1.75, 2.0); t.led(22.5 + k * 1.75, 3.35, 0.45, 0.22, G_, BLINK)
    usb(t, 29.7, 2.1); usb(t, 29.7, 3.1); t.rect(31.7, 2.0, 34.3, 3.4, (0.10, 0.16, 0.42), PLAST)
    rj45(t, 35.0, 2.0); t.led(35.1, 3.35, 0.45, 0.22, G_, BLINK)
    for k in range(2):
        x = 37.5 + k * 10.0
        t.rect(x, 0.6, x + 9.5, t.hc - 0.6, (0.18, 0.185, 0.19)); t.slots(x + 0.4, 0.8, x + 4.5, t.hc - 0.8, 0.5, 0.45)
        sfp(t, x + 5.0, 1.0, 1.7); sfp(t, x + 5.0, 3.0, 1.7); t.led(x + 7.2, 1.2, 0.45, 0.3, G_, BLINK); t.led(x + 7.2, 3.2, 0.45, 0.3, G_, BLINK)
    t.holes(57.7, 0.4, t.wc - 0.4, t.hc - 0.4, 0.4, 0.15)


def b_srv2u(t):
    t.fill(DGR)
    psu(t, 0.4, 0.3, 9.6, 5.1); psu(t, 0.4, 5.6, 9.6, 5.1)
    for k in range(4): rj45(t, 11.0 + k * 1.75, 7.8); t.led(11.1 + k * 1.75, 9.15, 0.45, 0.22, G_, BLINK)
    usb(t, 18.2, 7.9); usb(t, 18.2, 8.9); t.rect(20.2, 7.8, 22.8, 9.2, (0.10, 0.16, 0.42), PLAST)
    t.holes(11.0, 0.6, 22.8, 7.0, 0.42, 0.16)
    for k in range(8):
        x = 23.6 + k * 2.6
        t.rect(x, 0.5, x + 2.35, t.hc - 0.5, (0.17, 0.175, 0.18)); t.relief(x, 0.5, x + 2.35, t.hc - 0.5)
        if k in (1, 2, 5):
            sfp(t, x + 0.3, 2.0, 1.75); sfp(t, x + 0.3, 4.5, 1.75); t.led(x + 0.5, 3.3, 0.45, 0.25, G_, BLINK); t.led(x + 0.5, 5.8, 0.45, 0.25, G_, BLINK)
        else:
            t.slots(x + 0.3, 1.0, x + 2.05, t.hc - 1.0, 0.45, 0.5, vertical=False)
    t.holes(45.0, 0.6, t.wc - 0.5, t.hc - 0.6, 0.45, 0.17)


def b_gpu4u(t):
    t.fill(DGR)
    for k in range(8):
        x = 3.0 + k * 4.4
        t.rect(x, 0.6, x + 4.1, 14.6, (0.17, 0.175, 0.18)); t.relief(x, 0.6, x + 4.1, 14.6)
        if k % 2 == 0:
            for yy in (2.0, 5.0): sfp(t, x + 0.6, yy, 2.4, 1.1); t.led(x + 0.7, yy + 1.3, 0.5, 0.25, G_, BLINK)
        t.slots(x + 0.4, 8.0, x + 3.7, 14.0, 0.5, 0.5, vertical=False)
    t.holes(39.0, 0.6, 57.6, 14.6, 0.55, 0.22)
    for k in range(4): psu(t, 0.6 + k * 14.8, 15.2, 14.4, 6.5)


def b_sw(t):
    t.fill(BLK)
    for k in range(4):
        x = 2.0 + k * 9.1
        t.rect(x, 0.35, x + 8.8, t.hc - 0.35, DGR); t.relief(x, 0.35, x + 8.8, t.hc - 0.35)
        t.fan(x + 4.4, t.hc / 2, 2.35); t.led(x + 7.6, 0.6, 0.45, 0.3, G_, STEADY)
    psu(t, 39.0, 0.35, 9.4, t.hc - 0.7); psu(t, 48.6, 0.35, 9.4, t.hc - 0.7)


def b_patch(t):
    t.fill(BLK)
    for k in range(4):
        x = 6.6 + k * 12.3
        t.rect(x, 1.2, x + 10.0, 3.2, CREAM, PLAST)
        t.slots(x + 0.3, 1.4, x + 9.7, 3.0, 0.42, 0.45, (0.12, 0.25, 0.55), mt=PLAST)
    t.rect(2.0, 3.9, 58.3, 4.6, SIL, METAL)


def b_stor2u(t):
    t.fill(DGR)
    psu(t, 0.4, 0.4, 7.6, t.hc - 0.8, vert=True); psu(t, t.wc - 8.0, 0.4, 7.6, t.hc - 0.8, vert=True)
    for r in range(2):
        y = 0.4 + r * 5.2
        t.rect(8.5, y, 51.8, y + 5.0, (0.20, 0.205, 0.21)); t.relief(8.5, y, 51.8, y + 5.0)
        for k in range(4):
            x = 10.0 + k * 3.0
            t.rect(x, y + 1.6, x + 2.4, y + 2.7, SIL, METAL); t.rect(x + 0.2, y + 1.8, x + 2.2, y + 2.5, HOLE, HOLEM); t.led(x + 0.2, y + 3.0, 0.5, 0.3, G_, BLINK)
        for k in range(2): sfp(t, 24.0 + k * 2.2, y + 1.6, 1.9); t.led(24.1 + k * 2.2, y + 2.85, 0.5, 0.3, G_, BLINK)
        rj45(t, 30.0, y + 1.6); t.led(30.1, y + 3.0, 0.45, 0.25, G_, BLINK)
        t.holes(33.0, y + 0.6, 49.0, y + 4.4, 0.42, 0.16)
        for k, (c, m) in enumerate(((G_, STEADY), (AM, STEADY))): t.led(49.6, y + 1.0 + k * 1.2, 0.6, 0.4, c, m)


def b_stor4u(t):
    t.fill(DGR)
    for x0 in (1.0, 41.2):
        t.rect(x0, 0.6, x0 + 18.0, t.hc - 0.6, (0.16, 0.165, 0.17)); t.relief(x0, 0.6, x0 + 18.0, t.hc - 0.6)
        t.fan(x0 + 9.0, 7.0, 5.3); t.fan(x0 + 9.0, 15.6, 3.6)
        t.led(x0 + 1.0, 19.6, 0.6, 0.4, G_, STEADY)
    for r in range(2):
        y = 0.6 + r * 10.6
        t.rect(19.6, y, 40.8, y + 10.2, (0.20, 0.205, 0.21)); t.relief(19.6, y, 40.8, y + 10.2)
        for k in range(4):
            x = 20.6 + k * 3.0
            t.rect(x, y + 2.0, x + 2.4, y + 3.1, SIL, METAL); t.rect(x + 0.2, y + 2.2, x + 2.2, y + 2.9, HOLE, HOLEM); t.led(x + 0.2, y + 3.4, 0.5, 0.3, G_, BLINK)
        rj45(t, 34.0, y + 2.0); t.led(36.0, y + 2.2, 0.6, 0.4, G_, STEADY); t.led(36.0, y + 3.2, 0.6, 0.4, BL, STEADY)
        t.holes(20.4, y + 5.0, 40.0, y + 9.6, 0.45, 0.17)


def b_chassis(t):
    t.fill(BLK)
    for x0 in (2.0, 31.0):
        t.rect(x0, 0.5, x0 + 27.3, 26.0, DGR); t.relief(x0, 0.5, x0 + 27.3, 26.0)
        for r in range(2):
            for c in range(3): t.fan(x0 + 4.7 + c * 9.0, 6.6 + r * 12.4, 4.2)
        t.led(x0 + 25.5, 1.0, 0.6, 0.4, G_, STEADY)
    for k in range(4): psu(t, 2.0 + k * 14.1, 27.0, 13.7, 11.3, vert=True)


def side_panel(t):
    t.fill((0.06, 0.063, 0.068), PAINT)
    t.relief(0.6, 0.6, t.wc - 0.6, t.hc - 0.6, 0.6)
    t.rect(t.wc / 2 - 4.0, t.hc * 0.42, t.wc / 2 + 4.0, t.hc * 0.42 + 6.0, (0.03, 0.03, 0.033)); t.rect(t.wc / 2 - 3.0, t.hc * 0.42 + 1.5, t.wc / 2 + 3.0, t.hc * 0.42 + 2.5, SIL, METAL)
    for yy in (8.0, t.hc - 8.0):
        t.slots(10.0, yy - 3.0, t.wc - 10.0, yy + 3.0, 1.2, 0.35, (0.03, 0.03, 0.033), vertical=False)


def top_panel(t):
    t.fill((0.06, 0.063, 0.068))
    for x0 in (12.0, t.wc - 40.0):
        t.rect(x0, 15.0, x0 + 28.0, 30.0, (0.02, 0.02, 0.022)); t.slots(x0, 15.0, x0 + 28.0, 30.0, 0.25, 0.45, (0.10, 0.10, 0.11), mt=RUBBER)
    t.holes(20.0, 50.0, t.wc - 20.0, t.hc - 20.0, 2.0, 0.6, (0.02, 0.02, 0.022))


def filler(t):
    t.fill((0.04, 0.042, 0.046)); t.relief(0.3, 0.3, t.wc - 0.3, t.hc - 0.3, 0.4)
    for yy in np.arange(4.0, t.hc, U * 6): t.disc(t.wc - 1.4, yy, 0.25, SIL, METAL); t.disc(1.4, yy, 0.25, SIL, METAL)


def vcm_back(t):
    t.fill((0.05, 0.052, 0.056))
    for x in (6.0, 12.0, 18.0):
        for yy in np.arange(3.0, t.hc - 3.0, 9.0): t.rect(x, yy, x + 1.2, yy + 4.0, HOLE, HOLEM)


def pdu(t):
    t.fill(BLK); t.relief(0, 0, t.wc, t.hc)
    t.rect(0.6, 2.0, t.wc - 0.6, 9.0, (0.03, 0.03, 0.035)); t.led(1.0, 3.0, t.wc - 2.0, 3.6, BL, STEADY)
    t.led(1.4, 7.4, 0.7, 0.5, G_, STEADY); t.led(3.0, 7.4, 0.7, 0.5, AM, STEADY)
    y = 12.0
    for k in range(30):
        big = k % 5 == 4
        h = 3.3 if big else 2.6
        t.rect(0.9, y, t.wc - 0.9, y + h, (0.10, 0.10, 0.11), PLAST); t.rect(1.4, y + 0.4, t.wc - 1.6, y + h - 0.4, HOLE, HOLEM)
        t.led(t.wc - 1.4, y + 0.3, 0.45, 0.45, G_, STEADY)
        y += h + 2.9
    label(t, 0.8, t.hc - 6.0, t.wc - 1.6, 3.0)


def stripes(t):
    """a bundle's cables along u, one colour a band across v, with straps"""
    cols = ["blue", "blue", "yellow", "blue", "grey", "blue", "red", "blue", "blue", "green", "blue", "yellow", "white", "blue", "blue", "grey"]
    n = len(cols)
    for k, c in enumerate(cols):
        y0 = k * t.hc / n
        t.rect(0, y0, t.wc, y0 + t.hc / n, CABLE[c], RUBBER)
        t.rect(0, y0 + t.hc / n * 0.82, t.wc, y0 + t.hc / n, tuple(v * 0.55 for v in CABLE[c]), RUBBER)
    for x in (0.18 * t.wc, 0.62 * t.wc): t.rect(x, 0, x + 0.6, t.hc, (0.03, 0.03, 0.035), RUBBER)


def stripes_fibre(t):
    cols = ["aqua", "aqua", "orange", "aqua", "yellow", "aqua", "aqua", "orange"]
    n = len(cols)
    for k, c in enumerate(cols):
        y0 = k * t.hc / n
        t.rect(0, y0, t.wc, y0 + t.hc / n, CABLE[c], RUBBER); t.rect(0, y0 + t.hc / n * 0.8, t.wc, y0 + t.hc / n, tuple(v * 0.55 for v in CABLE[c]), RUBBER)
    for x in (0.3 * t.wc, 0.8 * t.wc): t.rect(x, 0, x + 0.6, t.hc, (0.03, 0.03, 0.035), RUBBER)


def cooler_front(t):
    t.fill((0.02, 0.02, 0.022), HOLEM)
    for cy in (88.0, 128.0, 168.0, 208.0):
        t.fan(t.wc / 2, cy, 18.0, blade=(0.30, 0.31, 0.32))
    t.holes(2.0, 2.0, t.wc - 2.0, t.hc - 2.0, 0.9, 0.36, (0.20, 0.205, 0.21), mt=PAINT, invert=True)
    t.rect(0, 0, t.wc, 2.0, (0.20, 0.205, 0.21)); t.rect(0, t.hc - 2.0, t.wc, t.hc, (0.20, 0.205, 0.21))
    t.rect(0, 0, 2.0, t.hc, (0.20, 0.205, 0.21)); t.rect(t.wc - 2.0, 0, t.wc, t.hc, (0.20, 0.205, 0.21))
    t.rect(30.0, 46.0, 80.0, 68.0, (0.15, 0.155, 0.16)); t.relief(30.0, 46.0, 80.0, 68.0)
    t.rect(34.0, 48.0, 76.0, 62.0, (0.03, 0.03, 0.035), GLASS)
    t.led(35.0, 49.0, 40.0, 12.0, BL, STEADY)
    for k, (c, m) in enumerate(((G_, STEADY), (G_, BLINK), (AM, STEADY))): t.led(36.0 + k * 3.0, 63.8, 1.2, 1.0, c, m)
    label(t, 60.0, 63.5, 14.0, 2.5)
    t.rect(t.wc - 8.0, 100.0, t.wc - 5.5, 135.0, SIL, METAL); t.relief(t.wc - 8.0, 100.0, t.wc - 5.5, 135.0)


def cooler_back(t):
    t.fill((0.04, 0.04, 0.045), HOLEM)
    t.slots(0, 0, t.wc, t.hc, 6.0, 0.08, (0.10, 0.10, 0.11), mt=PAINT)
    t.slots(0, 0, t.wc, t.hc, 6.0, 0.08, (0.10, 0.10, 0.11), vertical=False, mt=PAINT)
    t.holes(2.0, 2.0, t.wc - 2.0, t.hc - 2.0, 0.9, 0.36, (0.20, 0.205, 0.21), mt=PAINT, invert=True)
    for r in ((0, 0, t.wc, 2.0), (0, t.hc - 2.0, t.wc, t.hc), (0, 0, 2.0, t.hc), (t.wc - 2.0, 0, t.wc, t.hc)): t.rect(*r, (0.20, 0.205, 0.21))
    t.rect(6.0, 100.0, 8.5, 135.0, SIL, METAL); label(t, 40.0, t.hc - 14.0, 26.0, 6.0)


def power_back(t):
    t.fill((0.66, 0.67, 0.68), PAINT); t.relief(0.5, 0.5, t.wc - 0.5, t.hc - 0.5)
    for y0 in (6.0, t.hc - 40.0):
        t.slots(8.0, y0, t.wc - 8.0, y0 + 32.0, 1.6, 0.5, (0.08, 0.08, 0.09), vertical=False)
    t.rect(t.wc / 2 - 0.15, 40.0, t.wc / 2 + 0.15, t.hc - 42.0, (0.4, 0.4, 0.41))
    for k in range(6): t.disc(15.0 + k * 16.0, t.hc - 4.0, 1.8, (0.05, 0.05, 0.055), RUBBER)
    label(t, 10.0, 60.0, 22.0, 12.0); t.rect(10.5, 62.0, 31.5, 63.0, RED, PLAST)
    for x0 in (8.0, t.wc - 11.0): t.rect(x0, 110.0, x0 + 3.0, 140.0, SIL, METAL)


# (the machines: front tile, back tile, height in U, how far the front stands out of the rails' plane, full width (no side channels))
KINDS = {
    "srv1a":   dict(U=1, front=f_srv1a, back=b_srv1u, p=1.2, psu=(0.05, 0.25), io=0.45),
    "srv1b":   dict(U=1, front=f_srv1b, back=b_srv1u, p=1.4, psu=(0.05, 0.25), io=0.45),
    "srv2a":   dict(U=2, front=f_srv2a, back=b_srv2u, p=1.5, psu=(0.08, 0.08), io=0.3),
    "srv2b":   dict(U=2, front=f_srv2b, back=b_srv2u, p=1.6, psu=(0.08, 0.08), io=0.3),
    "gpu4u":   dict(U=4, front=f_gpu4u, back=b_gpu4u, p=2.0, psu=(0.12, 0.37), io=0.2),
    "blank1":  dict(U=1, front=f_blank, back=f_void, p=0.0),
    "blank2":  dict(U=2, front=f_blank, back=f_void, p=0.0),
    "tor":     dict(U=1, front=f_tor, back=b_sw, p=0.6, psu=(0.72, 0.88), io=None),
    "sw48":    dict(U=1, front=f_sw48, back=b_sw, p=0.6, psu=(0.72, 0.88), io=None),
    "patch":   dict(U=1, front=f_patch, back=b_patch, p=0.4, io=0.5),
    "hcm":     dict(U=1, front=f_hcm, back=f_void, p=5.5),
    "fiber":   dict(U=1, front=f_fiber, back=b_patch, p=0.5, io=0.5),
    "chassis": dict(U=7, front=f_chassis, back=b_chassis, p=1.5, psu=(0.12, 0.62), io=None),
    "ctrl":    dict(U=2, front=f_ctrl, back=b_stor2u, p=2.2, psu=(0.06, 0.94), io=0.45),
    "stor24":  dict(U=2, front=f_stor24, back=b_stor2u, p=1.5, psu=(0.06, 0.94), io=0.45),
    "stor12":  dict(U=2, front=f_stor12, back=b_stor2u, p=1.6, psu=(0.06, 0.94), io=0.45),
    "stor4u":  dict(U=4, front=f_stor4u, back=b_stor4u, p=2.4, psu=(0.15, 0.85), io=0.5),
    "ups_ctrl": dict(U=3, front=f_ups_ctrl, back=None, p=1.0, full=True),
    "ups_pm":  dict(U=3, front=f_ups_pm, back=None, p=1.5, full=True),
    "ups_byp": dict(U=3, front=f_ups_byp, back=None, p=0.8, full=True),
    "ups_batt": dict(U=3, front=f_ups_batt, back=None, p=1.2, full=True),
}

# ------------------------------------------------------------------------------------------------ the designs (bottom to top, 42U each)
DESIGNS = {
    "ServerA": ["blank2", "srv2a", "srv2a"] + ["srv1b"] * 7 + ["blank1"] + ["srv1b"] * 7 + ["blank1"] + ["srv1a"] * 8 + ["blank1"]
               + ["srv1a"] * 8 + ["hcm", "tor", "tor"],
    "ServerB": ["blank1", "srv2b", "srv2b", "srv2b", "srv2b", "gpu4u", "gpu4u", "blank1", "gpu4u", "gpu4u", "srv2a", "srv2a", "srv2a",
                "srv2a", "srv2a", "blank1", "srv1a", "srv1a", "hcm", "tor", "tor"],
    "Storage": ["blank2", "stor4u", "stor4u", "stor4u", "stor12", "stor12", "stor12", "stor12", "stor12", "stor24", "stor24", "stor24",
                "stor24", "stor24", "stor24", "ctrl", "ctrl", "blank1", "tor"],
    "Network": ["chassis", "blank1", "chassis", "blank1"] + ["patch", "hcm", "sw48", "sw48", "hcm", "patch"] * 4 + ["hcm", "fiber"],
    "Power":   ["ups_batt"] * 8 + ["ups_byp"] + ["ups_pm"] * 4 + ["ups_ctrl"],
    "Cooling": None,
}
ORDER = list(DESIGNS)
for _d, _l in DESIGNS.items():
    if _l is not None: assert sum(KINDS[k]["U"] for k in _l) == 42, (_d, sum(KINDS[k]["U"] for k in _l))
# (the eight pieces 971 writes, Heaven.ServerRack25_<n> / Tower.ServerRack25_<n>, a design each: the code takes the slot by a hash
# of the row and steps it along the row, so a row of racks shows the slots in turn; compute racks the most)
SLOTS = ["ServerA", "Storage", "ServerB", "Network", "ServerA", "Power", "ServerB", "Cooling"]

# ------------------------------------------------------------------------------------------------ the tiles
for name, K in KINDS.items():
    wc = WFULL if K.get("full") else W19
    pxcm = 1024 / wc if K.get("full") else PXCM
    tile("f_" + name, wc, HC[K["U"]], pxcm, K["front"])
    if K["back"] is not None:
        bn = "b_" + K["back"].__name__ + "_" + str(K["U"])
        if bn not in TILES: tile(bn, W19, HC[K["U"]], PXCM, K["back"])
        K["back_tile"] = bn
tile("side", 2 * DY, ZCAP - Z0, 2.0, side_panel)
tile("top", 2 * XW, 2 * DY, 1.2, top_panel)
tile("filler", SIDE - F19, ZTOP - Z0, 4.0, filler)
tile("vcm", SIDE - F19, ZTOP - Z0, 4.0, vcm_back)
tile("pdu", 5.6, 200.0, 7.2, pdu)
tile("stripes", 30.0, 4.0, 16.0, stripes)
tile("fibre", 30.0, 4.0, 16.0, stripes_fibre)
tile("cooler_front", 2 * SIDE, ZTOP - Z0, 7.0, cooler_front)
tile("cooler_back", 2 * SIDE, ZTOP - Z0, 4.4, cooler_back)
tile("power_back", 2 * SIDE, ZTOP - Z0, 4.4, power_back)
for nm, c, mt in (("steel", (0.055, 0.058, 0.064), PAINT), ("steel2", (0.10, 0.104, 0.11), PAINT), ("finger", (0.04, 0.042, 0.046), PLAST),
                  ("void", (0.015, 0.015, 0.017), HOLEM), ("chrome", SIL, METAL), ("pipe", (0.04, 0.04, 0.042), RUBBER),
                  ("ledbody", (0.05, 0.05, 0.05), GLASS), ("lgr", LGR, PLAST), ("grey", (0.48, 0.49, 0.50), PLAST),
                  ("bluegrey", BLUEG, PAINT), ("cream", CREAM, PLAST)):
    swatch(nm, c, mt)
for nm, c in CABLE.items(): swatch("c_" + nm, c, RUBBER)


def pack():
    cell = 16; n = A // cell; sky = [0] * n
    for t in sorted(TILES.values(), key=lambda t: (-t.h, -t.w)):
        wc = -(-(t.w + 2 * PAD) // cell); best = None
        for c in range(0, n - wc + 1):
            top = max(sky[c:c + wc])
            if best is None or top < best[0]: best = (top, c)
        top, c = best
        assert top + t.h + 2 * PAD <= A, f"the atlas is full at {t.name}"
        t.x = c * cell + PAD; t.y = top + PAD
        for k in range(c, c + wc): sky[k] = top + t.h + 2 * PAD
    return max(sky)


USED = pack()
for t in TILES.values():
    t.fn(t)
# (a grain over every tile: powder coat and plastic are never flat)
rng = np.random.default_rng(25)
BASE *= (1.0 + 0.05 * (rng.random((A, A, 1), dtype=np.float32) - 0.5))
np.clip(BASE, 0.0, 1.0, out=BASE)
for t in TILES.values():
    # (the gutter: each tile's edge pixels carried out PAD pixels, so its mips do not take a neighbour's colour)
    x0, y0, x1, y1 = t.x, t.y, t.x + t.w, t.y + t.h
    for arr in (BASE, MASK):
        arr[y0 - PAD:y0, x0:x1] = arr[y0:y0 + 1, x0:x1]; arr[y1:y1 + PAD, x0:x1] = arr[y1 - 1:y1, x0:x1]
        arr[y0 - PAD:y1 + PAD, x0 - PAD:x0] = arr[y0 - PAD:y1 + PAD, x0:x0 + 1]; arr[y0 - PAD:y1 + PAD, x1:x1 + PAD] = arr[y0 - PAD:y1 + PAD, x1 - 1:x1]


def save_png(name, arr, noncolor):
    img = bpy.data.images.new(name, A, A, alpha=True)
    px = np.ones((A, A, 4), np.float32); px[..., :3] = np.flipud(arr)
    img.pixels.foreach_set(px.ravel())
    if noncolor: img.colorspace_settings.name = "Non-Color"
    img.filepath_raw = os.path.join(OUT, name + ".png"); img.file_format = "PNG"; img.save()
    return img


IMG_BASE = save_png("T_Rack25_Base", BASE, False)
IMG_MASK = save_png("T_Rack25_Mask", MASK, True)
print("RACKS25 atlas", A, "used rows", USED, "tiles", len(TILES))


def uvr(t, fx0=0.0, fy0=0.0, fx1=1.0, fy1=1.0):
    """a tile's rect in UV (u0, v0 bottom, u1, v1 top), a part of it by fractions (fy from the top)"""
    inset = 0.5
    px0 = t.x + inset + fx0 * (t.w - 2 * inset); px1 = t.x + inset + fx1 * (t.w - 2 * inset)
    py0 = t.y + inset + fy0 * (t.h - 2 * inset); py1 = t.y + inset + fy1 * (t.h - 2 * inset)
    return (px0 / A, 1 - py1 / A, px1 / A, 1 - py0 / A)


def sw(name):
    t = TILES["sw_" + name]; c = ((t.x + t.w / 2) / A, 1 - (t.y + t.h / 2) / A)
    return (c[0], c[1], c[0], c[1])


# ------------------------------------------------------------------------------------------------ the geometry
BODY, LED = 0, 1


class Geo:
    def __init__(s): s.V = []; s.F = []; s.leds = 0

    def quad(s, o, u, v, mat, uv):
        """a rectangle from o along u and v (its normal u x v), its UV rect (u0, v0, u1, v1) from o's corner"""
        o = Vector(o); u = Vector(u); v = Vector(v)
        b = len(s.V); s.V += [o, o + u, o + u + v, o + v]
        u0, v0, u1, v1 = uv
        s.F.append(((b, b + 1, b + 2, b + 3), mat, [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]))

    def front(s, x0, x1, z0, z1, y, mat, uv): s.quad((x0, y, z0), (x1 - x0, 0, 0), (0, 0, z1 - z0), mat, uv)

    def back(s, x0, x1, z0, z1, y, mat, uv): s.quad((x1, y, z0), (x0 - x1, 0, 0), (0, 0, z1 - z0), mat, uv)

    def box(s, lo, hi, uv=None, faces="fbrltd", uvs=None):
        """an axis-aligned box: f front (-y), b back (+y), r right (+x), l left (-x), t top, d bottom"""
        (x0, y0, z0), (x1, y1, z1) = lo, hi
        U_ = lambda k: (uvs or {}).get(k, uv)
        if "f" in faces: s.quad((x0, y0, z0), (x1 - x0, 0, 0), (0, 0, z1 - z0), BODY, U_("f"))
        if "b" in faces: s.quad((x1, y1, z0), (x0 - x1, 0, 0), (0, 0, z1 - z0), BODY, U_("b"))
        if "r" in faces: s.quad((x1, y0, z0), (0, y1 - y0, 0), (0, 0, z1 - z0), BODY, U_("r"))
        if "l" in faces: s.quad((x0, y1, z0), (0, y0 - y1, 0), (0, 0, z1 - z0), BODY, U_("l"))
        if "t" in faces: s.quad((x0, y0, z1), (x1 - x0, 0, 0), (0, y1 - y0, 0), BODY, U_("t"))
        if "d" in faces: s.quad((x0, y1, z0), (x1 - x0, 0, 0), (0, y0 - y1, 0), BODY, U_("d"))

    def led(s, o, u, v, col, mode):
        k = s.leds; s.leds += 1
        uu = (col * 64 + (k % 64) + 0.5) / 256.0; vv = (mode * 128 + (k // 64) % 128 + 0.5) / 256.0
        s.quad(o, u, v, LED, (uu, vv, uu, vv))

    def tube(s, pts, r, sides, uv, aux=(0, 0, 1), ra=None, rb=None):
        """a tube along pts (no caps); its cross-section an ellipse of ra along aux (less the way) and rb across; UV: u along, v round"""
        ra = ra or r; rb = rb or r
        P = [Vector(p) for p in pts]; rings = []
        for i, p in enumerate(P):
            d = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized()
            a = Vector(aux) - d * d.dot(Vector(aux))
            if a.length < 1e-4: a = d.orthogonal()
            a.normalize(); b = d.cross(a).normalized()
            rings.append([p + a * (ra * math.cos(2 * math.pi * k / sides)) + b * (rb * math.sin(2 * math.pi * k / sides)) for k in range(sides)])
        u0, v0, u1, v1 = uv
        L = [0.0]
        for i in range(1, len(P)): L.append(L[-1] + (P[i] - P[i - 1]).length)
        for i in range(len(P) - 1):
            for k in range(sides):
                k2 = (k + 1) % sides
                b = len(s.V); s.V += [rings[i][k], rings[i][k2], rings[i + 1][k2], rings[i + 1][k]]
                fa = u0 + (u1 - u0) * L[i] / max(L[-1], 1e-6)
                fb = u0 + (u1 - u0) * L[i + 1] / max(L[-1], 1e-6)
                va = v0 + (v1 - v0) * k / sides; vb = v0 + (v1 - v0) * (k + 1) / sides
                s.F.append(((b, b + 1, b + 2, b + 3), BODY, [(fa, va), (fa, vb), (fb, vb), (fb, va)]))


def tile_leds(g, t, x0, x1, z0, z1, y, back=False):
    """a tile's lights over the face it is laid on (x0..x1 left to right as seen, z0..z1), 0.12 cm before it"""
    sx = (x1 - x0) / t.wc; sz = (z1 - z0) / t.hc
    for (lx, ly, lw, lh, col, mode) in t.leds:
        if not back:
            xa = x0 + lx * sx; za = z1 - (ly + lh) * sz
            g.led((xa, y - 0.12, za), (lw * sx, 0, 0), (0, 0, lh * sz), col, mode)
        else:
            xa = x1 - lx * sx; za = z1 - (ly + lh) * sz   # (x1, x0: the back seen from behind, its left at +x)
            g.led((xa, y + 0.12, za), (-lw * sx, 0, 0), (0, 0, lh * sz), col, mode)


def frame(g, closed_back=False):
    """the cabinet: side panels, the top, the plinth, the bars over the machines front and back, the inner back plate"""
    st = sw("steel")
    for sgn in (-1, 1):
        xa, xb = (SIDE, XW) if sgn > 0 else (-XW, -SIDE)
        side = uvr(TILES["side"])
        g.box((xa, -DY, 0.0), (xb, DY, ZCAP), uv=st, faces="fbrlt",
              uvs={("r" if sgn > 0 else "l"): side})
    g.box((-XW, -DY, ZCAP), (XW, DY, HT), uv=st, uvs={"t": uvr(TILES["top"])}, faces="fbrltd")
    g.box((-SIDE, -DY + 1.5, 0.0), (SIDE, DY - 1.5, Z0), uv=sw("steel"), faces="fbt")
    for y0, y1 in ((-DY, Y_FACE - 0.6), (Y_BACK + 1.0, DY)):
        g.box((-SIDE, y0, ZTOP), (SIDE, y1, ZCAP), uv=sw("steel2"), faces="fbd")
    if not closed_back:
        g.back(-SIDE, SIDE, Z0, ZTOP, 4.0, BODY, sw("void"))       # (the dark seen through the side channels from behind)


def stack(g, layout, cables_front=False):
    """the machines from the plinth up: their fronts (standing out by p, its edges), lights, backs and cords"""
    z = Z0; rows = []
    for kind in layout:
        K = KINDS[kind]; h = K["U"] * U
        za, zb = z + GAP / 2, z + h - GAP / 2
        xw = FW if K.get("full") else F19
        p = K["p"]; yf = Y_FACE - p
        t = TILES["f_" + kind]
        g.front(-xw, xw, za, zb, yf, BODY, uvr(t))
        if p > 0.05:
            edge = sw("steel2") if kind != "hcm" else sw("finger")
            g.box((-xw, yf, za), (xw, Y_FACE, zb), uv=edge, faces="rltd")
        tile_leds(g, t, -xw, xw, za, zb, yf)
        if K["back"] is not None:
            tb = TILES[K["back_tile"]]
            g.back(-F19, F19, za, zb, Y_BACK, BODY, uvr(tb))
            tile_leds(g, tb, -F19, F19, za, zb, Y_BACK, back=True)
        rows.append((kind, za, zb))
        z += h
    return rows


def rear_cables(g, rows, data_col="blue"):
    """each machine's power cords to the PDU on its +x side, its data cords to the -x channel; bundles up the channels; the PDUs"""
    pd = TILES["pdu"]
    for sgn in (1, -1):
        x = sgn * 43.0
        g.box((x - 2.8, Y_BACK - 1.0, 18.0), (x + 2.8, Y_BACK + 4.0, 218.0), uv=sw("steel"), faces="brlt",
              uvs={"b": uvr(pd)})
        tile_leds(g, pd, x - 2.8, x + 2.8, 18.0, 218.0, Y_BACK + 4.0, back=True)
    for x, r, c in ((-37.0, 2.6, "stripes"), (-43.5, 2.2, "stripes"), (-49.0, 1.8, "c_black"), (36.0, 1.6, "c_black"), (50.0, 1.6, "c_black")):
        uvx = uvr(TILES[c]) if c == "stripes" else sw(c)
        g.tube([(x, Y_BACK + 2.0, Z0 + 2.0), (x, Y_BACK + 2.0, ZTOP - 2.0), (x, Y_BACK - 12.0, ZTOP + 3.0)], r, 6, uvx)
    for i, (kind, za, zb) in enumerate(rows):
        K = KINDS[kind]
        if K["back"] is None: continue
        zc = (za + zb) / 2
        for fu in (K.get("psu") or ()):
            xs = F19 - fu * 2 * F19                     # (the back seen from behind: its left at +x)
            tx = 43.0 if xs > 0 else 36.0
            zt = min(max(zc, 22.0), 214.0)
            g.tube([(xs, Y_BACK + 0.6, zc), (xs, Y_BACK + 3.5, zc - 0.5), ((xs + tx) / 2 if xs > 0 else (xs - 36.0) / 2, Y_BACK + 5.0, zc - 1.5),
                    (tx - 2.0 if xs > 0 else -36.0, Y_BACK + 4.5, zt)], 0.42, 4, sw("c_black"))
        if K.get("io") is not None:
            xs = F19 - K["io"] * 2 * F19
            col = data_col if i % 3 else "yellow"
            g.tube([(xs, Y_BACK + 0.6, zc), (xs, Y_BACK + 2.5, zc), (-34.0, Y_BACK + 2.5, zc - 0.5), (-36.5, Y_BACK + 2.0, zc - 2.0)], 0.38, 4, sw("c_" + col))


def side_fillers(g):
    f = uvr(TILES["filler"])
    g.front(-SIDE, -F19, Z0, ZTOP, Y_FACE - 0.3, BODY, f)
    g.front(F19, SIDE, Z0, ZTOP, Y_FACE - 0.3, BODY, f)


def network_front(g, rows):
    """vertical cable managers each side (a back plate, fingers inside and out, bundles), patch cords from each panel and switch into them"""
    vb = uvr(TILES["vcm"])
    g.front(-SIDE, -F19, Z0, ZTOP, Y_FACE + 3.0, BODY, vb); g.front(F19, SIDE, Z0, ZTOP, Y_FACE + 3.0, BODY, vb)
    for sgn in (-1, 1):
        for k in range(42):
            z = Z0 + k * U + U * 0.2
            for xa, xb in ((31.0, 33.2), (52.6, 54.8)):
                x0, x1 = (xa, xb) if sgn > 0 else (-xb, -xa)
                g.box((x0, Y_FACE - 6.0, z), (x1, Y_FACE + 3.0, z + U * 0.6), uv=sw("finger"), faces="frltd")
        for x, r in ((37.0, 2.8), (42.5, 3.0), (48.0, 2.6)):
            g.tube([(sgn * x, Y_FACE - 2.0, Z0 + 1.0), (sgn * x, Y_FACE - 2.0, ZTOP + 1.0), (sgn * x, Y_FACE + 8.0, ZTOP + 5.0)], r, 6,
                   uvr(TILES["stripes"] if x < 45 else TILES["fibre"]))
    for kind, za, zb in rows:
        if kind not in ("patch", "sw48", "fiber"): continue
        zc = (za + zb) / 2; yf = Y_FACE - KINDS[kind]["p"]
        st = uvr(TILES["fibre" if kind == "fiber" else "stripes"])
        for sgn in (-1, 1):
            # (the half of the ports on this side: a strapped bundle out of the face, down into the next manager's fingers, to the side)
            g.tube([(sgn * 12.0, yf - 1.0, zc), (sgn * 20.0, yf - 3.0, zc - 0.4), (sgn * 27.0, yf - 4.0, zc - 1.2), (sgn * 31.5, yf - 3.8, zc - 2.4),
                    (sgn * 36.0, Y_FACE - 3.5, zc - 5.0)], 1.0, 4, st, aux=(0, 0, 1), ra=U * 0.32, rb=0.9)


def power_cabinet(g, rows):
    g.back(-SIDE, SIDE, Z0, ZTOP, DY - 1.5, BODY, uvr(TILES["power_back"]))
    for sgn in (-1, 1):   # (two cable glands on the top, the feeds)
        g.tube([(sgn * 30.0, DY - 20.0, HT - 0.5), (sgn * 30.0, DY - 20.0, HT + 0.0)], 5.0, 8, sw("pipe"))


def cooling_cabinet(g):
    t = TILES["cooler_front"]
    yd = -DY + 2.6
    g.front(-SIDE, SIDE, Z0, ZTOP, yd, BODY, uvr(t))
    tile_leds(g, t, -SIDE, SIDE, Z0, ZTOP, yd)
    tb = TILES["cooler_back"]
    g.back(-SIDE, SIDE, Z0, ZTOP, DY - 1.0, BODY, uvr(tb))
    # (the door's handle and hinges standing out; the chilled-water pipes up through the top)
    g.box((SIDE - 8.0, yd - 2.4, Z0 + 100.0), (SIDE - 5.5, yd, Z0 + 135.0), uv=sw("chrome"), faces="frltd")
    for z in (Z0 + 20.0, ZTOP - 20.0): g.box((-SIDE - 0.0, yd - 1.2, z), (-SIDE + 2.0, yd, z + 8.0), uv=sw("chrome"), faces="frltd")
    for x in (-18.0, 18.0):
        g.tube([(x, DY - 25.0, HT - 1.0), (x, DY - 25.0, HT + 0.0)], 4.2, 8, sw("pipe"))


def build(design):
    g = Geo()
    lay = DESIGNS[design]
    if design == "Cooling":
        frame(g, closed_back=True); cooling_cabinet(g)
    elif design == "Power":
        frame(g, closed_back=True); rows = stack(g, lay); power_cabinet(g, rows)
    else:
        frame(g); rows = stack(g, lay)
        if design == "Network": network_front(g, rows)
        else: side_fillers(g)
        rear_cables(g, rows, data_col="aqua" if design == "Storage" else "blue")
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap")
    vs = [bm.verts.new(v) for v in g.V]
    for idx, mat, uv in g.F:
        try: f = bm.faces.new([vs[i] for i in idx])
        except ValueError: continue
        f.material_index = mat
        for lp, t in zip(f.loops, uv): lp[uvl].uv = t
    me = bpy.data.meshes.new(design); bm.to_mesh(me); bm.free()
    me.materials.append(MAT_BODY); me.materials.append(MAT_LED)
    ob = bpy.data.objects.new(design, me); SCN.collection.objects.link(ob)
    return ob, g.leds


def make_materials():
    mb = bpy.data.materials.new("Rack25_Body"); mb.use_nodes = True
    nt = mb.node_tree; tx = nt.nodes.new("ShaderNodeTexImage"); tx.image = IMG_BASE
    bs = nt.nodes.get("Principled BSDF"); nt.links.new(tx.outputs["Color"], bs.inputs["Base Color"]); nt.nodes.active = tx
    ml = bpy.data.materials.new("Rack25_LED"); ml.use_nodes = True
    pal = bpy.data.images.new("RackLedPalette25", 4, 2)
    px = []
    for row in range(2):
        for c in range(4):
            col = LEDCOL[c]; px += [col[0], col[1], col[2], 1.0]
    pal.pixels = px
    nt = ml.node_tree; tl = nt.nodes.new("ShaderNodeTexImage"); tl.image = pal; tl.interpolation = "Closest"
    bs = nt.nodes.get("Principled BSDF"); nt.links.new(tl.outputs["Color"], bs.inputs["Base Color"]); nt.nodes.active = tl
    return mb, ml


MAT_BODY, MAT_LED = make_materials()


def export_fbx(ob, path):
    for o in SCN.objects: o.select_set(False)
    ob.select_set(True); bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"}, apply_unit_scale=True, global_scale=1.0,
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False, path_mode="STRIP")


def ue_bounds(ob):
    vs = [v.co for v in ob.data.vertices]
    lo = [min(v[i] for v in vs) for i in range(3)]; hi = [max(v[i] for v in vs) for i in range(3)]
    return {"min": [round(lo[0], 2), round(-hi[1], 2), round(lo[2], 2)], "max": [round(hi[0], 2), round(-lo[1], 2), round(hi[2], 2)]}


# ------------------------------------------------------------------------------------------------ pictures
def setup_render():
    SCN.render.engine = "BLENDER_WORKBENCH"
    sh = SCN.display.shading
    sh.light = "STUDIO"; sh.color_type = "TEXTURE"; sh.show_cavity = True; sh.cavity_type = "BOTH"
    sh.show_object_outline = False; sh.show_shadows = False; sh.show_specular_highlight = True
    w = bpy.data.worlds.new("W"); w.color = (0.55, 0.58, 0.62); SCN.world = w
    SCN.render.film_transparent = False
    SCN.view_settings.view_transform = "Standard"


def camera(name, loc, tgt, lens=35, ortho=None):
    cd = bpy.data.cameras.new(name); cam = bpy.data.objects.new(name, cd); SCN.collection.objects.link(cam)
    cam.location = loc
    cam.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    cd.lens = lens; cd.clip_start, cd.clip_end = 1.0, 5000.0
    if ortho: cd.type = "ORTHO"; cd.ortho_scale = ortho
    return cam


def shoot(cam, path, res=(900, 1500)):
    SCN.render.resolution_x, SCN.render.resolution_y = res
    SCN.camera = cam; SCN.render.filepath = path
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(cam, do_unlink=True)


def pictures(ob, name):
    others = [o for o in SCN.objects if o.type == "MESH" and o != ob]
    for o in others: o.hide_render = True
    zc = HT / 2
    shoot(camera("f", (0, -800, zc), (0, 0, zc), ortho=HT * 1.06), os.path.join(PV, name + "_front.png"))
    shoot(camera("b", (0, 800, zc), (0, 0, zc), ortho=HT * 1.06), os.path.join(PV, name + "_back.png"))
    shoot(camera("s", (800, 0, zc), (0, 0, zc), ortho=HT * 1.06), os.path.join(PV, name + "_side.png"))
    shoot(camera("q", (210, -330, 215), (0, 0, 115), lens=32), os.path.join(PV, name + "_three_quarter.png"), res=(1200, 1400))
    shoot(camera("qb", (-190, 330, 200), (0, 0, 115), lens=32), os.path.join(PV, name + "_back_three_quarter.png"), res=(1200, 1400))
    # (close-ups: a front and a back at the eye's height, 70 cm across)
    shoot(camera("cf", (0, -400, 150), (0, 0, 150), ortho=118), os.path.join(PV, name + "_front_close.png"), res=(1600, 900))
    shoot(camera("cb", (0, 400, 120), (0, 0, 120), ortho=118), os.path.join(PV, name + "_back_close.png"), res=(1600, 900))
    shoot(camera("cq", (60, -150, 175), (-5, -55, 140), lens=40), os.path.join(PV, name + "_detail.png"), res=(1600, 1000))
    for o in others: o.hide_render = False


# ------------------------------------------------------------------------------------------------ the run
jpath = os.path.join(os.path.dirname(OUT), "racks25.json")
data = json.load(open(jpath, encoding="utf-8")) if os.path.exists(jpath) and ONLY else {}
data["units"] = "cm; Unreal axes, the front toward the mesh's +Y (as SM_server; 948's pieces turn it to +X); origin mid footprint, bottom z 0"
data["source_rack"] = {"mesh": "/Game/Data_Center/Meshes/Server/SM_server", "bounds_cm": {"min": [-57.44, -64.58, -0.12], "max": [57.44, 64.59, 251.19]},
                       "measured": "the asset's bounding box (its FBox in SM_server.uasset)"}
data["slots"] = SLOTS
data["material_slots"] = ["Rack25_Body", "Rack25_LED"]
data["textures"] = {"T_Rack25_Base": "sRGB base colour", "T_Rack25_Mask": "linear: R occlusion, G roughness, B metallic"}
data["atlas_px"] = A
data["led_uv"] = ("colour floor(u*4): 0 green 1 amber 2 blue 3 white; unit floor(u*256) + 256*floor(v*256); v < 0.5 steady, v >= 0.5 blinking")
data["scale"] = {"times_real": S, "u_cm": round(U, 3), "face_19in_cm": round(2 * F19, 2), "first_u_z_cm": Z0}
data.setdefault("designs", {})
if PV: setup_render()
built = []
for name in ORDER:
    if ONLY and name not in ONLY: continue
    ob, nled = build(name)
    tris = sum(len(p.vertices) - 2 for p in ob.data.polygons)
    led_tris = sum(len(p.vertices) - 2 for p in ob.data.polygons if p.material_index == LED)
    b = ue_bounds(ob)
    data["designs"][name] = {"fbx": name + ".fbx", "mesh": "SM_ServerRack25_" + name, "triangles": tris, "led_triangles": led_tris, "lights": nled,
                             "bounds_cm": b, "units": DESIGNS[name] if DESIGNS[name] else ["cooling cabinet"]}
    print("RACKS25", name, "triangles", tris, "lights", nled, "bounds", b)
    export_fbx(ob, os.path.join(OUT, name + ".fbx"))
    built.append(ob)
if PV:
    for ob in built: pictures(ob, ob.name)
    # (the lineup: every design side by side, three-quarter from the front)
    for i, ob in enumerate(built): ob.location.x = (i - (len(built) - 1) / 2) * 130.0
    n = len(built)
    shoot(camera("l", (n * 40.0, -560 - n * 40.0, 260), (0, 0, 120), lens=30), os.path.join(PV, "lineup.png"), res=(2000, 1100))
    shoot(camera("lb", (-n * 40.0, 560 + n * 40.0, 260), (0, 0, 120), lens=30), os.path.join(PV, "lineup_back.png"), res=(2000, 1100))
json.dump(data, open(jpath, "w", encoding="utf-8"), indent=1)
print("RACKS25 written", jpath)

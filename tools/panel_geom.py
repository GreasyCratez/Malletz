"""panel_geom.py - where everything sits on Malletz's eight pages, in final screen pixels (1280 x 628).

The print painter (panel_paint.py), the Blender bakes (render_plates.py), the engine's touch map (panel.py) and the skin
(make_skin.py) all read this one file, so the art, the hardware and the touch areas cannot drift apart.

The bake's camera is orthographic and tilted TILT degrees, so a rectangle on the panel stays a rectangle on the screen
and a point of the panel's top lands exactly where it is written here. Only things that stand up shift upwards, by
height * sin(TILT) * PPU pixels.

The instrument: a pale matte panel with dark brown print between walnut cheeks; black knobs with brass collars; dark
glass read-outs. PLAY has the bars themselves: twenty of them, C to G, over brass tubes in a dark well.
Same route as Strataz, Contourz and Tinez (handbook references/synth-panel.md).
"""
import math
import os

import panel

W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))    # a circle on the panel is this much flatter on the screen
PANEL_Z = 0.42                    # top of the panel over the chassis
CHEEK = 36                        # each walnut cheek, in screen pixels
KNOB = (0.33, 0.37)               # skirt radius and height, in units (1 unit = PPU pixels)
CAP = 0.56                        # the cap's radius, in skirt radii
SWEEP = 270.0                     # a knob's travel in degrees, centred on 12 o'clock

HEADER_Y = 32                     # centre line of the header print
RULE_Y = 57
COL_TOP, COL_BOT = 64, 620        # a column's printed frame
TAB_H = 26                        # its title tab
ROW0, PITCH, CELL_H = 98, 129, 124
WIN_H = 42                        # a read-out's glass

# ---- the colours every tool shares (RGB) -----------------------------------------------------------------------------
CREAM = (228, 217, 196)           # the panel as painted
INK = (44, 28, 20)                # print
SOFT = (92, 72, 58)               # notes, the page's description
RULE = (160, 142, 120)            # thin lines
TAB = (96, 38, 26)                # a column's title tab: rosewood
TAB_TEXT = (250, 240, 222)
BRASS = (222, 172, 84)            # brass, as light
BRASS_INK = (140, 92, 28)         # brass, as print: the tubes', the motor's and the second player's tabs
ACCENT = (206, 84, 44)            # the focus outline; the zero of a knob that goes both ways
WARM = (250, 240, 220)            # live text on dark glass


def columns_x(page):
    """(x of the first column, column width, gap)."""
    return (728, 250, 8) if page == "PLAY" else (44, 292, 8)


def cell_rect(page, c, r):
    x0, w, gap = columns_x(page)
    x = x0 + (w + gap) * c
    return (x + 5, ROW0 + PITCH * r, x + w - 5, ROW0 + PITCH * r + CELL_H)


def parts(cell):
    """Where a cell's parts are: knob centre on the panel, the name's left-middle point, the read-out's glass."""
    x0, y0, x1, y1 = cell
    return dict(knob=(x0 + 50, y0 + 66), name=(x0 + 104, y0 + 36), window=(x0 + 100, y0 + 56, x1 - 9, y0 + 56 + WIN_H))


# ---- PLAY's left side: the bars -------------------------------------------------------------------------------------
LIVE_FRAME = (44, COL_TOP, 720, COL_BOT)
WELL = (54, 98, 710, 566)                 # the dark well the bars hang in
BAR_X0, BAR_PITCH, BAR_W = 63.0, 53.2, 48
SHARP_W = 44
NAT_TOP, NAT_LONG, NAT_SHORT = 314, 206, 168       # naturals hang from one line and get shorter
SHARP_BOT, SHARP_LONG, SHARP_SHORT = 298, 184, 152   # sharps stand on one line
PAD = (58, 104, 706, 528)                 # the touch pad: x0, y0, width, height below
PAD = (PAD[0], PAD[1], PAD[2] - PAD[0], PAD[3] - PAD[1])
CUT = 4                                   # a bar's picture is this much bigger than the bar on every side
LEGEND = (62, 594, "Tap or slide. The middle is round, the ends are thin.")
MPE_BUTTON = (594, 579)


def bars():
    """every bar on the screen, naturals first: (x0, y0, x1, y1), whole pixels"""
    out = []
    n = panel.NATURALS
    for k in range(n):
        x = BAR_X0 + BAR_PITCH * k + (BAR_PITCH - BAR_W) / 2.0
        h = NAT_LONG + (NAT_SHORT - NAT_LONG) * k / (n - 1.0)
        out.append((int(round(x)), NAT_TOP, int(round(x)) + BAR_W, int(round(NAT_TOP + h))))
    for _, k in panel.SHARPS:
        x = BAR_X0 + BAR_PITCH * (k + 1) - SHARP_W / 2.0
        h = SHARP_LONG + (SHARP_SHORT - SHARP_LONG) * k / (n - 1.0)
        out.append((int(round(x)), int(round(SHARP_BOT - h)), int(round(x)) + SHARP_W, SHARP_BOT))
    return out


def tubes():
    """the brass tubes: (centre x, top y, bottom y, radius in pixels): one behind every bar, their ends in an arch"""
    out = []
    b = bars()
    for k in range(panel.NATURALS):
        x0, y0, x1, y1 = b[k]
        u = k / (panel.NATURALS - 1.0)
        out.append(((x0 + x1) / 2.0, y0 + 8, 556 - 26 * u + 5 * math.cos(2 * math.pi * u), 17.5))
    for (x0, y0, x1, y1) in b[panel.NATURALS:]:
        out.append(((x0 + x1) / 2.0, y0 + 14, NAT_TOP + 6, 15.5))
    return out


# ---- what is on each page -------------------------------------------------------------------------------------------
PAGES = [t[0] for t in panel.TABS]
SUBTITLE = {
    "PLAY": "mallet synthesizer",
    "BAR": "overtones, mallet, morph and bow",
    "TUBE": "tuned tubes, membranes, body and motor",
    "ROLL": "two hands on one key or a chord",
    "WEAVE": "two players share the chord you hold",
    "KEYS": "tuning, condition and the halo pad",
    "COLOUR": "drive, chorus and an old sampler",
    "SPACE": "echo, room and output",
}
# Notes: (column, title, paragraphs). They fill the columns a page does not use; panel_paint breaks the lines.
NOTES = {
    "KEYS": [(3, "TRY THIS", ["Seven Equal with Balafon and some Buzz is a village orchestra.",
                              "Slendro and Pelog suit the Gong Chime. Every key plays its nearest note of the scale.",
                              "Serial No. is another set of bars from the same workshop."])],
    "SPACE": [(3, "ONE HAND", ["Roll on Press: play a chord, then lean into the keys. It rolls faster and louder.",
                               "Mod wheel: the motor, until ROLL says otherwise.",
                               "MPE: press rolls one note, slide moves the mallet along the bar."])],
}
NOTE_SIZE, NOTE_PITCH, NOTE_GAP = 23, 30, 17

# A cell's printed name drops its column's own word. PREFIX is tried in order; NAMES overrides by parameter id.
PREFIX = ("Overtone ", "Tube ", "Buzz ", "Box ", "Rattle ", "Motor ", "Bow ", "Roll ", "Partner ", "Halo ", "Chorus ", "Echo ", "Room ", "Key ")
NAMES = {"strike": "POINT", "mtouch": "MORPH TOUCH", "mkey": "MORPH KEY", "ptouch": "POINT TOUCH", "touch": "TOUCH", "hard": "MALLET", "rrate": "SPEED",
         "rattle": "RATTLE", "rtone": "RATTLE TONE", "rpress": "PRESS", "mspeed": "SPEED", "box": "BOX", "bsize": "BOX SIZE",
         "rmix": "ROOM", "mlevel": "LEVEL", "tune": "FINE TUNE", "baroct": "SCREEN OCT", "spread": "KEY SPREAD", "dead": "DEAD STROKE",
         "key": "KEY", "over": "LEVEL"}
OWN = {"Buzz": "AMOUNT", "Bow": "AMOUNT", "Halo": "AMOUNT", "Chorus": "AMOUNT", "Lo-Fi": "AMOUNT", "Echo": "AMOUNT", "Room": "AMOUNT",
       "Tubes": "AMOUNT", "Motor": "AMOUNT", "Drive": "AMOUNT", "Roll": "MODE"}      # a column's own amount
BRASS_TABS = {"TUBES", "MOTOR", "PLAYER TWO"}       # brass tabs: what belongs to the tubes, and the second player


def short(i, caption=""):
    pid, name = panel.params[i][:2]
    if name.upper() == caption and name in OWN:
        return OWN[name]
    if pid in NAMES:
        return NAMES[pid]
    for pre in PREFIX:
        if name.startswith(pre) and len(name) > len(pre):
            name = name[len(pre):]
            break
    return name.upper()


def columns(page):
    """[(caption, frame rectangle, [(parameter index, cell rectangle)])] for a page's Q-Link columns."""
    x0, w, gap = columns_x(page)
    out = []
    for c, (caption, ids) in enumerate(panel.pages[page]):
        x = x0 + (w + gap) * c
        out.append((caption, (x, COL_TOP, x + w, COL_BOT), [(i, cell_rect(page, c, r)) for r, i in enumerate(ids)]))
    return out


def cells(page):
    """Every knob cell of a page: (parameter index, cell rectangle, printed name)."""
    return [(i, q, short(i, caption)) for caption, _, col in columns(page) for i, q in col]


def notes(page):
    """(frame rectangle, title, x, first line's centre y, text width, paragraphs) for each block of notes."""
    x0, w, gap = columns_x(page)
    out = []
    for c, title, paragraphs in NOTES.get(page, []):
        assert c >= len(panel.pages[page]), "notes go in a spare column"
        x = x0 + (w + gap) * c
        out.append(((x, COL_TOP, x + w, COL_BOT), title, x + 18, COL_TOP + 62, w - 34, paragraphs))
    return out


def plate(page, kind="plate"):
    return "%s_%s.png" % (kind, page.lower().replace("-", ""))


CHASSIS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "chassis")

"""Malletz's skin: the live parts on top of the rendered instrument.

    python tools/make_skin.py build/params.json skins --preview docs/skin-preview

The pages are 3D plates baked once with Blender (tools/panel_paint.py, then tools/render_plates.py -> tools/chassis/,
checked in). This script needs only Pillow + NumPy and writes skins/ (TUI.json, Q-Links.json, PNGs):

  knobs      the plate holds the knob; one film strip holds its engraved pointer (handbook
             shared/knob_indent_line.py, copied into tools/)
  read-outs  the plate holds the dark glass; the live value is a warm white Label on it
  the bars   PLAY: every bar is a film strip (at rest, and struck at three strengths) driven by its own lamp, a display
             parameter the engine sets. Four sets, wood, metal, glass and stone: Bar A picks which one shows
  the finger one XYPad over all the bars; its puck is the head of a mallet. The engine turns its two values into strokes

Six function keys, every page in vertical Q-Link columns (top knob = top control); the page lists and the parameter
order come from tools/panel.py, every position from tools/panel_geom.py. The MPE button is the build's (mpe_ui.json).
"""
import argparse
import json
import math
import os
import sys
from pathlib import Path
from PIL import Image, ImageDraw

here = Path(__file__).resolve().parent
sdk = Path(os.getenv("MPC_SDK", here.parents[2]))
sys.path.insert(0, str(sdk / "tools"))
from gen_ui import (  # noqa: E402
    Obj, obj, entry, component_definition as comp, action,
    knob_filmstrip_data, overlay_component, knob_overlay_data, dump_json,
)
import art, gc_mark, panel  # noqa: E402  # gc_mark prints the Greasy.wtf mark via panel_paint.py
import panel_geom as G  # noqa: E402
from knob_indent_line import indent_line_strip  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("params", type=Path)
ap.add_argument("out", type=Path)
ap.add_argument("--preview", type=Path, required=True)
args = ap.parse_args()
for path in (args.out, args.preview):
    path.mkdir(parents=True, exist_ok=True)

P = json.loads(args.params.read_text(encoding="utf-8"))["params"][:len(panel.params)]           # after ours come the standard MPE settings: the build draws their page
assert len(P) == len(panel.params) and all(p["name"] == q[1] for p, q in zip(P, panel.params)), \
    "tools/panel.py and %s disagree" % args.params

ID = panel.ID
CHASSIS = here / "chassis"
PTR = json.loads((CHASSIS / "pointer.json").read_text(encoding="utf-8"))

WARM = G.WARM
FOCUS = G.ACCENT
KNOB_BOX = 72                     # the pointer strip's frame: the whole knob is the drag area
POINTER_FRAMES = 101
VALUE_SIZE = 28

# ---- what the previews show in the places the engine fills in while it plays: a chord just struck, the mallet on it --
CHORD = {0: 3, 2: 1, 4: 2, 7: 1}                 # screen bar: strength
SHOW = {ID["l%02d" % n]: CHORD.get(n, 0) / (panel.LEVELS - 1.0) for n in range(len(G.bars()))}
SHOW.update({ID["padx"]: 0.049, ID["pady"]: 0.262})


def handle(i): return "Parameter %d" % i
def rect(*v): return " ".join(str(int(round(x))) for x in v)
def argb(c): return "ff%02x%02x%02x" % tuple(c[:3])
def norm(i): return SHOW.get(i, P[i]["default"])


assets = {}
defs = {"knob overlay": overlay_component("KnobOverlay", knob_overlay_data(False), "ff1c1512")}
tabs, links, touch = [], [], []
ACTS = [
    action("Mouse Down", "Q-Link", "Data", ""),
    action("Double Click", "Show Overlay", "Data", "knob overlay"),
    action("Enter Pressed", "Show Overlay", "Data", "knob overlay"),
]


def asset(name, make):
    if name not in assets:
        assets[name] = make()
    return name


def frame_of(name, frames, v):
    im = assets[name]
    h = im.height // frames
    f = min(frames - 1, max(0, int(round(v * (frames - 1)))))
    return im.crop((0, f * h, im.width, (f + 1) * h))


def shown(i):
    """Preview only: what the MPC's value label shows. That is the engine's value text alone; the MPC does not add
    the parameter's unit field (SDK docs/host-contract.md), so a unit has to be in the text itself."""
    return P[i]["display"]


def value_label(col, size, just="left"):
    return obj(
        ("version", 1),
        ("textStyle", obj(
            ("version", 1),
            ("font", obj(("version", 1), ("name", "Titillium Web"), ("style", "SemiBold"), ("height", float(size)))),
            ("colour", argb(col)),
            ("justification", just + " verticallyCentred"),
            ("case", "Original"),
        )),
        ("type", "Value"),
        ("handleName", "Data"),
    )


def focus(w, h, col):
    return entry(
        "focus", "Focus",
        obj(("version", 1), ("backgroundColour", "10ffffff"), ("outlineColour", argb(col)),
            ("backgroundInset", 1.0), ("outlineThickness", 2.0)),
        rect(0, 0, w, h), "No", "Show", "WhenFocussed",
    )


def film(file, frames):
    return Obj([("version", 2), ("imageType", "FilmStrip"), ("colour", "0"), ("image", file), ("numFrames", frames), ("handleName", "Data")])


def pointer_strip(paint=(250, 244, 230)):
    """The cap's cream line, turning in the plate's own tilt. One strip serves every knob: the camera is orthographic."""
    c = KNOB_BOX / 2.0
    return indent_line_strip(
        KNOB_BOX, POINTER_FRAMES, (c, c + PTR["dy"]), (PTR["rx"], 0), (0, -PTR["ry"]),
        sweep=G.SWEEP, rho=(0.16, 0.95), width=0.19, depth=1.0, paint=paint,
    )


def live_text(x, y, w, h, s, size, col):
    """Preview only: roughly what the MPC's own value label will show."""
    ImageDraw.Draw(fg).text((x, y + h / 2.0), s, font=art.font(int(round(size * 0.72)), "bold"), fill=col, anchor="lm")


def cell(i, q):
    """One knob with its live value: the whole cell selects its Q-Link column, the knob's own box turns it."""
    x0, y0, x1, y1 = q
    w, h = x1 - x0, y1 - y0
    p = G.parts(q)
    kx, ky = p["knob"]
    wx0, wy0, wx1, wy1 = p["window"]
    file = asset("pointer.png", pointer_strip)
    text_w = wx1 - wx0 - 12
    key = "cell %d %d" % (w, text_w)
    if key not in defs:
        defs[key] = comp(
            ACTS,
            [
                focus(w, h, FOCUS),
                entry("knob", "Knob", knob_filmstrip_data(file, POINTER_FRAMES),
                      rect(kx - x0 - KNOB_BOX / 2, ky - y0 - KNOB_BOX / 2, KNOB_BOX, KNOB_BOX), "No", "Show", "Always"),
                entry("value", "Label", value_label(WARM, VALUE_SIZE), rect(wx0 - x0 + 9, wy0 - y0, text_w, wy1 - wy0), "No", "Show", "Always"),
            ],
            "00000000",
        )
    kids.append(entry(P[i]["name"], key, obj(("version", 1), ("handleName", "Data")),
                      rect(x0, y0, w, h), "Yes", "Hide", "Always", remap=[("Data", handle(i))]))
    touch.append((len(tabs), P[i]["name"], x0, y0, w, h))
    s = shown(i)
    assert art.font(int(round(VALUE_SIZE * 0.72)), "bold").getlength(s) <= text_w, "value too wide: %s" % s
    live_text(wx0 + 9, wy0, text_w, wy1 - wy0, s, VALUE_SIZE, WARM)
    fg.alpha_composite(frame_of(file, POINTER_FRAMES, norm(i)), (int(kx - KNOB_BOX / 2), int(ky - KNOB_BOX / 2)))


def the_bars():
    a, kinds = ID["bara"], len(panel.BARS)
    c, now = G.CUT, int(round(norm(a) * (kinds - 1)))
    for look, lo, hi in panel.LOOKS:
        sheet = Image.open(CHASSIS / ("bars_%s.png" % look)).convert("RGB")
        n = len(G.bars())
        cw, ch = sheet.width // n, sheet.height // panel.LEVELS
        when = "RangedEnabling/%d/%d/%d/%s" % (lo, hi, kinds, handle(a)) if hi > lo else "IndexedEnabling/%d/%d/%s" % (lo, kinds, handle(a))
        for k, (x0, y0, x1, y1) in enumerate(G.bars()):
            w, h = x1 - x0 + 2 * c, y1 - y0 + 2 * c
            strip = Image.new("RGB", (w, h * panel.LEVELS))
            for lv in range(panel.LEVELS):
                strip.paste(sheet.crop((k * cw, lv * ch, k * cw + w, lv * ch + h)), (0, lv * h))
            file = "%s_%02d.png" % (look, k)
            assets[file] = strip
            i = ID["l%02d" % k]
            kids.append(entry("%s %d" % (look, k + 1), "Image", film(file, panel.LEVELS), rect(x0 - c, y0 - c, w, h), "No", "Hide", "Always",
                              remap=[("Data", handle(i))], invalidating=[when]))
            if lo <= now <= hi:
                fg.paste(frame_of(file, panel.LEVELS, norm(i)).convert("RGBA"), (x0 - c, y0 - c))
    x, y, w, h = G.PAD
    im = assets[asset("mallet.png", art.mallet)]
    ix, iy = ID["padx"], ID["pady"]
    kids.append(entry("play the bars", "XYPad", obj(("version", 1), ("xPositionHandle", handle(ix)), ("yPositionHandle", handle(iy)), ("image", "mallet.png")),
                      rect(x, y, w, h), "No", "Show", "Always"))
    touch.append((len(tabs), "play the bars", x, y, w, h))
    assert json.loads((here.parent / "mpe_ui.json").read_text())["button"] == dict(zip("xy", G.MPE_BUTTON)), "mpe_ui.json and panel_geom.py disagree"
    bx, by = G.MPE_BUTTON                       # the build adds this button; nothing else may lie there
    touch.append((len(tabs), "MPE button", bx, by, 120, 36))
    px, py = x + norm(ix) * w - im.width / 2.0, y + (1 - norm(iy)) * h - im.height / 2.0
    fg.alpha_composite(im, (int(round(px)), int(round(py))))


# ---- page plumbing -------------------------------------------------------------------------------------------
def begin(name):
    global bg, fg, kids
    bg = Image.open(CHASSIS / G.plate(name)).convert("RGBA")
    assert bg.size == (G.W, G.H)
    fg = Image.new("RGBA", bg.size)
    kids = []


def qmap(groups):
    q = {13 + c - 4 * r: v for c, col in enumerate(groups) for r, v in enumerate(col)}
    return Obj(("Q-Link %d" % n, q.get(n, -1)) for n in range(1, 17))


def finish(name, groups, boxes):
    num = len(tabs)
    _, key, sub = panel.TABS[num]
    assert panel.TABS[num][0] == name
    file = "page_%d.png" % num
    assets[file] = bg.convert("RGB")
    tabs.append(obj(
        ("version", 1),
        ("tabName", name),
        ("fnKeyIndex", key),
        ("fnKeySubIndex", sub),
        ("componentDefinition", comp([], kids, argb(G.CREAM), bg_image=file)),
        ("qlinkBoundsData", boxes),
    ))
    links.append(obj(("Tab", key + 1), ("SubTab", sub + 1), ("Bank Direction", "Column"), ("Q-Links", qmap(groups))))
    im = bg.copy()
    im.alpha_composite(fg)
    im.convert("RGB").save(args.preview / ("%d-%s.png" % (num + 1, name)))
    d = ImageDraw.Draw(im)
    for b in boxes:
        x, y, w, h = map(int, b.split())
        d.rounded_rectangle((x, y, x + w, y + h), 6, outline=(220, 60, 30), width=2)
    im.convert("RGB").save(args.preview / ("%d-%s (Q-Link frames).png" % (num + 1, name)))


def build_page(name):
    begin(name)
    if name == "PLAY":
        the_bars()
    groups, boxes = [], []
    for caption, (fx0, fy0, fx1, fy1), col in G.columns(name):
        for i, q in col:
            cell(i, q)
        groups.append([i for i, _ in col])
        boxes.append(rect(fx0 + 3, G.ROW0 - 3, fx1 - fx0 - 6, G.PITCH * (len(col) - 1) + G.CELL_H + 6))
    finish(name, groups, boxes)


for name in G.PAGES:
    build_page(name)
art.tile_art().save(args.params.parent / "tile_art.png")

# The 16 knobs in the MPC's Program mode: PLAY's two columns as they stand, then the roll and the tubes, then the players and the space.
PROGRAM_MODE = [[panel.params[i][0] for i in ids] for _, ids in panel.pages["PLAY"]] + [["roll", "rrate", "tube", "buzz"], ["weave", "halo", "emix", "volume"]]

# ---- checks ---------------------------------------------------------------------------------------------------
for a in range(len(touch)):
    for b in range(a + 1, len(touch)):
        ta, na, ax, ay, aw, ah = touch[a]
        tb, nb, bx, by, bw, bh = touch[b]
        if ta == tb and ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah:
            sys.exit("touch areas overlap on page %d: %s / %s" % (ta + 1, na, nb))
placed = {n for _, n, *_ in touch}
assert "play the bars" in placed
missing = [p[1] for p in panel.params[:panel.SOUND] if p[1] not in placed]
assert not missing, "not on any page: %s" % missing
assert len(tabs) == len(panel.TABS)

total = 0
for name, im in assets.items():
    im.save(args.out / name, optimize=True)
    if not name.startswith("page_"):
        total += im.width * im.height * 4
        if name.split("_")[0] not in [q[0] for q in panel.LOOKS]:
            print("  %-16s %4d x %-6d %5.2f MB" % (name, im.width, im.height, im.width * im.height * 4 / 1e6))
print("skin: %d images, film strips and pictures unpack to %.1f MB (pages %.1f MB)" %
      (len(assets), total / 1e6, len(tabs) * G.W * G.H * 4 / 1e6))

strings = [obj(("key", handle(p["index"])), ("value", p["choices"]))
           for p in P if p["choices"] and panel.params[p["index"]][6] == "choice"]
info = obj(("version", 1), ("type", "CompleteDescription"))
tui = obj(
    ("version", 1),
    ("componentDefinitions", obj(
        ("version", 2),
        ("importFiles", []),
        ("localComponentDefinitions", [obj(("key", k), ("value", v)) for k, v in defs.items()]),
    )),
    ("replacementStrings", strings),
    ("info", info),
    ("tabs", tabs),
)
q = obj(
    ("version", 4),
    ("info", info),
    ("Screen Mode Q-Links", obj(("version", 4), ("map", links))),
    ("Program Mode Q-Links", qmap([[ID[k] for k in col] for col in PROGRAM_MODE])),
)
for fn, data in (("TUI", obj(("pageData", tui))), ("Q-Links", q)):
    (args.out / (fn + ".json")).write_text(dump_json(data) + "\n", encoding="utf-8")

"""One ordered contract for Malletz: the parameter list (order and ids are permanent once released), the page and Q-Link
column of each parameter, and src/mz_params.h for the engine. tools/make_skin.py imports it to draw the skin.

    python tools/panel.py        writes src/mz_params.h and refreshes plugin.json
"""
import json, pathlib

VERSION = "0.1.1"
UID = "Mltz"
DESCRIPTION = ("Mallet synthesizer: marimba, xylophone, vibraphone, balafon, kalimba, steel pan, glass and more, fifteen kinds of bar "
               "worked out as vibrating bars, not samples, with a Morph between any two. Choose the mallet, where it lands, the "
               "tuned tubes, buzzing membranes, a motor and a bow. Hold a key for real rolls (press harder, roll faster), and let "
               "Weave play interlocking patterns for two players. Playable bars on the screen, MPE, six tunings, halo pad, "
               "lo-fi, echo and room.")
root = pathlib.Path(__file__).resolve().parents[1]

# The order matters: the first page shows wood, metal, glass or stone bars by the place in this list (LOOKS).
BARS = ["Marimba", "Xylophone", "Balafon", "Log Drum", "Bamboo", "Vibraphone", "Glockenspiel", "Celeste", "Kalimba", "Music Box",
        "Steel Pan", "Gong Chime", "Tubular Bell", "Glass", "Stone"]
LOOKS = [("wood", 0, 4), ("metal", 5, 12), ("glass", 13, 13), ("stone", 14, 14)]
SYNC = ["Free", "1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32", "1/32 T"]
MSYNC = ["Free", "1 Bar", "1/2", "1/4", "1/8 D", "1/8", "1/8 T", "1/16"]
ROLLS = ["Off", "Press", "Hold"]
STYLES = ["Hands", "Ripple", "Together", "Rain", "Bounce"]
PATTERNS = ["Up", "Down", "Up Down", "Skip", "Gyil", "Kingdom", "Eighteen", "Tumbao", "Cradle", "Clap", "Broken", "Wander"]
RATES = ["1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"]
PARTNERS = ["Off", "Gaps", "Follow", "Mirror"]
VOICES = ["-1 Oct", "Same", "Next Note", "+5th", "+1 Oct"]
TUNINGS = ["Equal", "Just", "Seven Equal", "Slendro", "Pelog", "Mbira"]
KEYS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
CHORUSES = ["Quad", "Ensemble", "Tri", "Swarm", "Vibrato"]
ETIMES = ["1/16", "1/8 T", "1/8", "1/8 D", "1/4", "1/4 D", "1/2", "Slap", "Tape"]
WHEELS = ["Motor", "Morph", "Mallet", "Roll Speed", "Bow", "Off"]
OCTS = ["-1 Oct", "Same", "+1 Oct"]
OFFON = ["Off", "On"]

pages = {}      # page -> list of columns, each (caption, [parameter indices])
params = []     # (id, name, default, lo, hi, unit, kind, choices, decimals)
slots = []


def page(label):
    global cols
    cols = pages.setdefault(label, [])


def col(caption):
    global slots
    slots = []
    cols.append((caption, slots))


def add(id, name, val, lo=0, hi=100, unit="%", kind="float", choices=None, dec=0):
    slots.append(len(params))
    params.append((id, name, val, lo, hi, unit, kind, choices, dec))


def again(*ids):
    """parameters shown in a second place"""
    for id in ids:
        slots.append(("ref", id))


def both(id, name, val=0):
    add(id, name, val, -100, 100, "")


def choice(id, name, opts, index=0):
    add(id, name, index, 0, len(opts) - 1, "", "choice", opts)


def whole(id, name, val, lo, hi, unit=""):
    add(id, name, val, lo, hi, unit, "int")


# Parameter 0 is the master volume: the MPC nudges parameter 0 on every load. It is drawn on SPACE (OUT).
add("volume", "Volume", -8, -40, 6, "dB", dec=1)

page("PLAY")
col("BARS")
choice("bara", "Bar A", BARS, 0)
choice("barb", "Bar B", BARS, 5)
add("morph", "Morph", 0)                             # the bar itself changes from A to B: pitch of its overtones, their ring, its tube
add("hard", "Mallet", 42)                            # yarn to brass: how long the mallet stays on the bar
col("STRIKE")
add("strike", "Strike Point", 24)                    # 0 = the middle of the bar, 55 = over the cord (thin), 100 = the end
both("ring", "Ring")                                 # every bar shorter or longer
add("motor", "Motor", 0)                             # the fans in the tubes
again("rmix")

page("BAR")
col("OVERTONES")
both("over", "Overtones")                            # louder or softer against the note
both("oring", "Overtone Ring")
both("warp", "Overtone Tune")                        # squeezed together or spread apart
add("dead", "Dead Stroke", 0)                        # the mallet stays on the bar
col("MALLET")
add("weight", "Weight", 40)                          # heavier: longer contact, more thump
add("stick", "Stick", 30)                            # the click of the mallet itself
add("touch", "Hard By Touch", 55)                    # hard playing = harder mallet
add("mlevel", "Mallet Level", 100)                   # 0 leaves only the bow
col("MORPH")
both("mtouch", "Morph By Touch")
both("mkey", "Morph By Key")
add("human", "Human", 30)                            # no two strokes land alike
both("ptouch", "Point By Touch")                     # hard notes move towards the end (+) or the middle (-)
col("BOW")
add("bow", "Bow", 0)                                 # a bow keeps the bar singing while the key is down
add("bswell", "Bow Swell", 45)
add("bgrit", "Bow Grit", 25)
add("bedge", "Bow Edge", 30)                         # how much of the overtones the bow brings out

page("TUBE")
col("TUBES")
add("tube", "Tubes", 60)                             # the tuned pipe under each bar
add("ttune", "Tube Tune", 0, -100, 100, "ct")        # off the note: quieter, but the bar rings longer
add("tring", "Tube Ring", 35)
col("BUZZ")
add("buzz", "Buzz", 0)                               # a thin membrane over a hole in the tube
add("bpoint", "Buzz Point", 35)                      # how hard you must play before it speaks
add("btone", "Buzz Tone", 45)
add("bgrain", "Buzz Grain", 35)
col("BOX")
add("box", "Box", 10)                                # the wooden body
add("bsize", "Box Size", 50)
add("rattle", "Rattle", 0)                           # shells and bottle caps that jump along
add("rtone", "Rattle Tone", 50)
col("MOTOR")
again("motor")
add("mspeed", "Motor Speed", 4.2, 0.3, 12, "Hz", "log", dec=2)
choice("msync", "Motor Sync", MSYNC, 0)
add("fans", "Motor Fans", 50)                        # left and right fans together (0) or opposite (100)

page("ROLL")
col("ROLL")
choice("roll", "Roll", ROLLS, 1)                     # Press: push into a held key to roll; Hold: every held key rolls
choice("rstyle", "Roll Style", STYLES, 0)
add("rrate", "Roll Speed", 11, 2, 24, "Hz", "log", dec=1)       # strokes a second
choice("rsync", "Roll Sync", SYNC, 0)
col("FEEL")
both("rswell", "Roll Swell")
add("rloose", "Roll Loose", 30)
add("rlevel", "Roll Level", 72)
add("rpress", "Press Depth", 60)                     # how much pressing speeds up and lifts the roll
col("STICKING")
add("flam", "Flam", 0, 0, 120, "ms")                 # a second, softer stroke
add("ripple", "Ripple", 0, 0, 90, "ms")              # chords spread from the first key to the last
add("hdamp", "Hand Damp", 0)                         # a new note stops the ones before it
add("release", "Release", 100)                       # 100 = the bar rings out when the key is up
col("TOUCH")
both("curve", "Touch Curve")
add("dyn", "Dynamics", 70)
choice("wheel", "Mod Wheel", WHEELS, 0)
whole("bend", "Bend", 2, 0, 12, "st")

page("WEAVE")
col("PLAYER ONE")
choice("weave", "Weave", OFFON, 0)                   # hold a chord: two players share it
choice("wpat", "Pattern", PATTERNS, 4)
choice("wrate", "Rate", RATES, 3)
whole("woct", "Octaves", 1, 1, 3)
col("PLAYER TWO")
choice("partner", "Partner", PARTNERS, 1)
choice("pvoice", "Partner Voice", VOICES, 4)
whole("pshift", "Partner Shift", 0, 0, 15, "steps")
add("pdrift", "Partner Drift", 0, 0, 4, "%", dec=2)  # plays a hair faster and slides out of step
col("FEEL")
add("swing", "Swing", 0)
add("accent", "Accent", 40)
add("rests", "Rests", 0)                             # leaves notes out by chance
choice("latch", "Latch", OFFON, 0)
col("STAGE")
add("plevel", "Partner Level", 0, -18, 6, "dB", dec=1)
both("phard", "Partner Mallet")
add("stage", "Stage", 60)                            # the players left and right

page("KEYS")
col("TUNING")
choice("tuning", "Tuning", TUNINGS, 0)
choice("key", "Key", KEYS, 0)
whole("trans", "Transpose", 0, -24, 24, "st")
add("tune", "Fine Tune", 0, -100, 100, "ct")
col("CONDITION")
add("age", "Age", 12)                                # every bar a little different
whole("serial", "Serial No.", 7, 1, 99)
add("spread", "Key Spread", 35)                      # low bars left, high bars right
whole("baroct", "Screen Octave", 0, -3, 3)
col("HALO")
add("halo", "Halo", 0)                               # a soft held pad behind the bars
add("hswell", "Halo Swell", 45)
add("hshade", "Halo Shade", 30)
choice("hoct", "Halo Octave", OCTS, 1)

page("COLOUR")
col("DRIVE")
add("drive", "Drive", 0)
add("bass", "Bass", 0, -12, 12, "dB", dec=1)
add("treble", "Treble", 0, -12, 12, "dB", dec=1)
add("squeeze", "Squeeze", 0)
col("CHORUS")
add("cmix", "Chorus", 0)
choice("ctype", "Chorus Type", CHORUSES, 0)
add("crate", "Chorus Rate", 0.5, 0.05, 8, "Hz", "log", dec=2)
add("cdepth", "Chorus Depth", 55)
col("LO-FI")
add("lofi", "Lo-Fi", 0)                              # how much of this column and the next
add("hcut", "High Cut", 5200, 900, 18000, "Hz", "log")
add("wow", "Wow", 40)
add("dust", "Dust", 30)
col("SAMPLER")
add("bits", "Bit Crush", 25)
add("srate", "Rate Crush", 25)
add("tape", "Tape Drive", 40)
add("hiss", "Hiss", 22)

page("SPACE")
col("ECHO")
add("emix", "Echo", 0)
choice("etime", "Echo Time", ETIMES, 3)
add("efb", "Echo Repeat", 35, 0, 95)
add("etone", "Echo Tone", 45)
col("ROOM")
add("rmix", "Room", 18)
add("rsize", "Room Size", 45)
add("rdamp", "Room Damp", 45)
add("air", "Room Air", 30)
col("OUT")
again("volume")
add("width", "Width", 100, 0, 200)

# Screen parameters, after the sound. Not on a Q-Link, not automatable, no text. The finger sets the first two; the engine sets
# the lamps, one per bar on the screen: how hard it is ringing.
NATURALS = 12                                        # C to G, an octave and a half
SHARPS = [(1, 0), (3, 1), (6, 3), (8, 4), (10, 5), (13, 7), (15, 8), (18, 10)]      # (semitone, the natural to its left)
NAT_SEMI = [0, 2, 4, 5, 7, 9, 11, 12, 14, 16, 17, 19]
LEVELS = 4                                           # pictures of a bar: at rest and three strengths
page("LIVE")
col("LIVE")
add("padx", "Finger X", 0.5, 0, 1, "", dec=4)
add("pady", "Finger Y", 0, 0, 1, "", dec=4)
for _n in range(NATURALS + len(SHARPS)):
    add("l%02d" % _n, "Bar Light %d" % (_n + 1), 0, 0, 1, "")

ID = {p[0]: i for i, p in enumerate(params)}
for _cols in pages.values():
    for _, s in _cols:
        s[:] = [ID[x[1]] if isinstance(x, tuple) else x for x in s]
SOUND = ID["padx"]
TABS = [("PLAY", 0, 0), ("BAR", 1, 0), ("TUBE", 1, 1), ("ROLL", 2, 0), ("WEAVE", 3, 0), ("KEYS", 4, 0), ("COLOUR", 5, 0), ("SPACE", 5, 1)]


def generate():
    import panel_geom as G
    p = {"name": "Malletz", "manufacturer": "GreasyCratez", "author": "GreasyCratez", "version": VERSION, "sdk-version": "1.2", "format": "vst2",
         "kind": "instrument", "uid": UID, "numInputs": 0, "numOutputs": 2, "category": "Synth", "supportsMPE": True,
         "file32": "VST/malletz-arm32.so", "file64": "VST/malletz-arm64.so", "description": DESCRIPTION,
         "url": "https://greasy.wtf/cratez", "license": "MIT"}
    (root / "plugin.json").write_text(json.dumps(p, indent=2) + "\n")
    # the bars on the screen, as fractions of the touch pad (y up): x0, x1, y0, y1, semitone
    px, py, pw, ph = G.PAD
    bars = ["{%.5ff, %.5ff, %.5ff, %.5ff, %d}" % ((b[0] - px) / pw, (b[2] - px) / pw, 1 - (b[3] - py) / ph, 1 - (b[1] - py) / ph, s)
            for b, s in zip(G.bars(), NAT_SEMI + [s for s, _ in SHARPS])]
    src = ["// Written by tools/panel.py: do not edit. The order and the ids are permanent.", "#pragma once",
           '#include "mpc_plugin.h"', "namespace mz {", "enum Param { " + ", ".join("k" + a[0] for a in params) + ", Count };",
           "constexpr int kSound = k%s, kLights = %d, kLevels = %d, kNaturals = %d;" % (params[SOUND][0], len(bars), LEVELS, NATURALS),
           "struct ScreenBar { float x0, x1, y0, y1; int semi; };",
           "constexpr ScreenBar screenBar[kLights] = {\n    " + ",\n    ".join(bars) + "\n};",
           "inline mpc::Param descriptor(int i) {", "    switch (i) {"]
    for i, (id, name, v, lo, hi, u, k, c, dec) in enumerate(params):
        a = '%s,%s,%s,""' % (lo, hi, v)              # the unit is part of the value's text, so no host shows it twice
        if k in ("float", "log"):
            a += ",%d" % dec
        if k == "choice":
            a = "{" + ",".join(json.dumps(t) for t in c) + "}," + str(v)
        src.append('    case %d: return mpc::%sParam("%s","%s",%s);' % (i, k, id, name, a))
    (root / "src/mz_params.h").write_text("\n".join(src + ["    default: return {};", "    }", "}",
        "constexpr const char* unitOf[] = {" + ",".join('"%s"' % p[5] for p in params) + "};", "}"]) + "\n")
    print("panel: %d parameters (%d sound), %d pages" % (len(params), SOUND, len(TABS)))


if __name__ == "__main__":
    generate()

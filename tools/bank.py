"""Malletz factory programs: the source of truth. Writes src/mz_bank.h.

    python tools/bank.py            write the header (uses tools/bank_levels.json when it is there)
    python tools/bank.py --level    read build/levels0..3.txt (written by the probe) and store a Volume for every program
                                    so they all play at about the same loudness, then write the header

A program is a name plus the parameters that differ from the defaults (ids from tools/panel.py; a choice may be given
by its name). Names are moods and places, never brands or artists.
"""
import json, sys, pathlib
import panel

root = pathlib.Path(__file__).resolve().parents[1]
TARGET_DB = -19.0       # RMS of the probe's chord over three seconds
PEAK_MAX = 0.70         # ... but never a peak above this
FLOOR_DB = -20.5        # ... unless its loudest fifth of a second falls below this (6 dB under the middle program): then its first moment is rounded off a little


def prog(name, **kw):
    v = {}
    for k, x in kw.items():
        assert k in panel.ID, (name, k)
        p = panel.params[panel.ID[k]]
        if isinstance(x, str):
            assert p[6] == "choice" and x in p[7], (name, k, x)
            x = p[7].index(x)
        v[k] = x
    return name, v


PROGRAMS = [
    # ---- wood ----
    prog("Rosewood Hall"),                                                         # the defaults: a concert marimba in a good room
    prog("Low Marimba", trans=-12, hard=26, weight=62, tube=85, tring=48, rmix=22, spread=45),
    prog("Yarn and Rosewood", hard=12, touch=30, stick=8, tube=78, tring=52, strike=8, rmix=26, rsize=58),
    prog("Two Mallet Etude", hard=58, touch=70, stick=42, strike=30, rmix=12, dyn=85),
    prog("Bright Xylophone", bara="Xylophone", hard=78, stick=48, tube=45, box=6, rmix=14, trans=12),
    prog("Ragtime Bones", bara="Xylophone", hard=88, stick=60, strike=40, tube=30, over=18, rmix=8, rsize=25, age=35, trans=12),
    prog("Village Gourds", bara="Balafon", tube=80, tring=42, buzz=52, bpoint=26, btone=48, tuning="Seven Equal", hard=52, box=28, rmix=10, age=30),
    prog("Buzz and Dust", bara="Balafon", tube=92, buzz=78, bpoint=12, bgrain=60, tuning="Seven Equal", hard=60, stick=45, rattle=22, drive=18, rmix=8, age=48, serial=31),
    prog("Hollow Log", bara="Log Drum", hard=48, weight=70, box=40, bsize=72, stick=36, trans=-12, rmix=14),
    prog("Night Bamboo", bara="Bamboo", hard=46, tube=88, tring=50, tuning="Slendro", ripple=22, rmix=34, rsize=66, air=48),
    prog("Lithophone", bara="Stone", hard=64, stick=40, tube=20, rmix=30, rsize=72, air=42, strike=30),
    # ---- metal ----
    prog("Slow Fans", bara="Vibraphone", motor=58, mspeed=3.8, release=62, hard=34, tube=72, rmix=24, stick=10),
    prog("No Motor", bara="Vibraphone", release=58, hard=40, stick=16, tube=58, rmix=18, spread=48),
    prog("Late Set Vibes", bara="Vibraphone", motor=42, mspeed=5.4, release=66, hard=28, bass=1.5, treble=-2, squeeze=18, cmix=18, ctype="Ensemble", rmix=20),
    prog("Stage Bells", bara="Glockenspiel", hard=74, stick=30, tube=0, release=100, trans=12, rmix=26, rsize=60, spread=50),
    prog("Paper Celeste", bara="Celeste", hard=30, stick=22, tube=66, release=70, rmix=22, trans=12),
    prog("Thumbs", bara="Kalimba", tuning="Just", hard=44, stick=34, box=46, bsize=40, rmix=12, tube=20, spread=22),
    prog("Bottle Caps", bara="Kalimba", tuning="Mbira", hard=56, stick=46, box=52, rattle=66, rtone=58, rmix=10, tube=20, age=36, serial=12),
    prog("Wind It Up", bara="Music Box", hard=62, stick=44, tube=0, trans=12, box=36, bsize=22, rmix=18, age=42, serial=54, human=50),
    prog("Oil Drum Sun", bara="Steel Pan", hard=36, stick=14, tube=0, rmix=20, cmix=12, trans=12, touch=75),
    prog("Bronze Kettles", bara="Gong Chime", tuning="Pelog", hard=40, tube=30, rmix=30, rsize=62, spread=60, ring=-15),
    prog("Shimmer Pairs", bara="Gong Chime", barb="Vibraphone", morph=35, tuning="Slendro", hard=52, cmix=22, ctype="Vibrato", crate=5.2, cdepth=16, rmix=34, rsize=68),
    prog("Tower Tubes", bara="Tubular Bell", hard=66, weight=60, tube=0, rmix=36, rsize=78, spread=20, stick=20),
    # ---- glass, and things that are two things ----
    prog("Wine Glass Row", bara="Glass", hard=36, stick=10, tube=40, rmix=38, rsize=72, air=58, release=88),
    prog("Wood Into Metal", morph=50, rmix=22, tube=70, release=82),
    prog("Hit For Metal", morph=20, mtouch=90, barb="Vibraphone", hard=38, release=80, rmix=20),
    prog("Wood Below Glass", barb="Glass", morph=50, mkey=90, hard=40, rmix=28, spread=48),
    prog("Kalimarimba", bara="Marimba", barb="Kalimba", morph=48, box=34, hard=46, rmix=16),
    prog("Pan and Rosewood", bara="Steel Pan", barb="Marimba", morph=42, hard=34, tube=52, rmix=20, trans=12),
    prog("Impossible Bar", bara="Xylophone", barb="Tubular Bell", morph=55, warp=38, oring=22, hard=58, rmix=34, rsize=70),
    prog("Squeezed Iron", bara="Vibraphone", warp=-55, over=35, hard=60, rmix=26, release=72, stick=26),
    prog("Wheel Is Morph", morph=0, barb="Glass", wheel="Morph", tube=60, rmix=24),
    # ---- rolls ----
    prog("Endless Marimba", roll="Hold", rrate=12.5, rswell=35, hard=24, tube=82, tring=50, rmix=30, rsize=62),
    prog("Press To Roll", bara="Marimba", roll="Press", rrate=9.5, rpress=85, hard=30, tube=76, rmix=24, rlevel=78),
    prog("Ripple Chords", roll="Hold", rstyle="Ripple", rrate=16, rloose=22, ripple=26, hard=32, rmix=28, tube=75),
    prog("Tin Roof Rain", bara="Glockenspiel", barb="Bamboo", morph=45, roll="Hold", rstyle="Rain", rrate=9, rloose=90, hard=50, rmix=36, rsize=66, air=55, trans=12),
    prog("Dropped Mallet", bara="Xylophone", roll="Hold", rstyle="Bounce", rrate=6, hard=60, stick=40, rmix=18),
    prog("Sixteenths By Hand", bara="Marimba", roll="Hold", rsync="1/16", rloose=12, hard=48, human=45, rmix=12, squeeze=20),
    prog("Vibes Tremolando", bara="Vibraphone", roll="Hold", rrate=14, rswell=60, hard=14, stick=4, release=64, rmix=30, motor=20),
    # ---- the bow ----
    prog("Bowed Vibes", bara="Vibraphone", bow=72, bswell=52, bgrit=30, mlevel=0, release=66, roll="Off", tube=60, rmix=34, rsize=70),
    prog("Bowed Glass", bara="Glass", bow=70, bswell=62, bedge=52, bgrit=14, mlevel=0, release=74, roll="Off", rmix=44, rsize=80, air=60),
    prog("Struck Then Sung", bara="Vibraphone", bow=44, bswell=74, hard=44, release=64, roll="Off", motor=32, rmix=30),
    prog("Wooden Choir", bara="Marimba", bow=62, bswell=58, bedge=12, bgrit=45, mlevel=30, hard=18, roll="Off", cmix=48, ctype="Tri", rmix=36, rsize=70),
    # ---- two players ----
    prog("Two at the Gyil", bara="Balafon", tube=82, buzz=46, bpoint=28, tuning="Seven Equal", weave="On", wpat="Gyil", wrate="1/16", partner="Gaps", pvoice="+1 Oct", rmix=10, hard=54, accent=55),
    prog("Court Xylophones", bara="Xylophone", barb="Log Drum", morph=40, weave="On", wpat="Kingdom", wrate="1/16", partner="Gaps", pvoice="Next Note", hard=64, stage=85, rmix=10, tube=20),
    prog("Eighteen Hands", weave="On", wpat="Eighteen", wrate="1/16", partner="Follow", pshift=3, pvoice="+1 Oct", hard=46, rmix=22, stage=80, accent=25),
    prog("Slipping Out Of Step", weave="On", wpat="Clap", wrate="1/16", partner="Follow", pvoice="Same", pdrift=0.6, stage=100, hard=50, accent=20, rmix=16),
    prog("Vibes Cradle", bara="Vibraphone", weave="On", wpat="Cradle", wrate="1/16 T", partner="Mirror", pvoice="+1 Oct", release=60, motor=36, mspeed=3.2, hard=26, rmix=32),
    prog("Tumbao Tubes", bara="Marimba", weave="On", wpat="Tumbao", wrate="1/16", partner="Gaps", pvoice="+1 Oct", plevel=-6, hard=52, tube=80, squeeze=24, rmix=12),
    prog("Music Box Wander", bara="Music Box", weave="On", wpat="Wander", wrate="1/8", woct=2, partner="Follow", pshift=5, pvoice="+5th", rests=30, tube=0, rmix=34, rsize=66, emix=28, trans=12),
    prog("Interlocking Bronze", bara="Gong Chime", tuning="Pelog", weave="On", wpat="Up Down", woct=2, wrate="1/16", partner="Gaps", pvoice="Same", ring=-30, hdamp=40, hard=60, rmix=24, stage=90),
    # ---- pads, echoes, dub ----
    prog("Halo Marimba", halo=58, hswell=48, hshade=22, hard=30, rmix=34, rsize=66, cmix=20),
    prog("Morning Kalimba", bara="Kalimba", halo=42, hswell=60, hshade=10, hoct="-1 Oct", box=34, emix=34, etime="1/8 D", rmix=30, tube=20),
    prog("Dub Bars", hard=36, tube=82, emix=62, etime="1/8 D", efb=60, etone=28, bass=3, drive=16, rmix=16, dead=12),
    prog("Vibes On Water", bara="Vibraphone", motor=66, mspeed=6.2, fans=100, cmix=45, ctype="Swarm", emix=26, etime="1/4 D", rmix=44, rsize=80, air=55, release=80, hard=24),
    prog("Frozen Bells", bara="Glockenspiel", barb="Glass", morph=55, halo=34, hoct="+1 Oct", hshade=5, hard=56, rmix=50, rsize=88, air=75, ring=20),
    # ---- lo-fi ----
    prog("Dusty Vibes", bara="Vibraphone", motor=44, mspeed=4.6, release=60, hard=26, lofi=66, dust=46, hiss=26, hcut=4200, wow=46, rmix=12),
    prog("Third Hand Marimba", lofi=78, wow=66, tape=62, hcut=3200, hiss=36, dust=12, hard=40, rmix=14, age=45),
    prog("Twelve Bit Bars", bara="Xylophone", barb="Vibraphone", morph=30, lofi=72, bits=48, srate=56, wow=6, dust=4, hiss=4, tape=50, hcut=8200, hard=62, rmix=8),
    prog("Worn Music Box", bara="Music Box", lofi=70, wow=78, hcut=4800, dust=38, hiss=30, trans=12, tube=0, age=60, serial=77, rmix=26),
    # ---- bass, percussion, beyond ----
    prog("Log Bass", bara="Log Drum", trans=-24, hard=40, tube=95, tring=62, weight=74, drive=34, squeeze=42, bass=4, rmix=0, spread=0, stick=18, dyn=45),
    prog("Rubber Marimba Bass", trans=-24, hard=22, tube=100, tring=66, drive=22, squeeze=38, bass=3, rmix=4, spread=0, dyn=48),
    prog("Dead Strokes", dead=70, squeeze=35, hard=58, stick=52, weight=60, tube=62, rmix=8, box=26),
    prog("Click Factory", bara="Stone", barb="Bamboo", morph=50, ring=-65, hard=86, stick=80, strike=70, rattle=40, drive=26, rmix=10, tuning="Slendro"),
    prog("Rust and Rosewood", bara="Marimba", barb="Gong Chime", morph=38, drive=62, squeeze=45, buzz=55, bpoint=14, tube=84, hard=60, age=70, serial=66, rmix=14),
    prog("Off The Edge", bara="Glass", barb="Stone", morph=35, warp=70, strike=100, ring=35, hard=70, emix=40, etime="1/8", efb=55, rmix=40, rsize=82, ptouch=40),
]


def main():
    levels_file = root / "tools/bank_levels.json"
    levels = json.loads(levels_file.read_text()) if levels_file.exists() else {}
    if "--level" in sys.argv:
        import math
        for line in [l for f in sorted((root / "build").glob("levels[0-3].txt")) for l in f.read_text().splitlines()]:
            parts = line.split("\t")
            if len(parts) < 5 or parts[0] != "LEVEL":
                continue
            name, rms, peak = parts[1], float(parts[2]), float(parts[3])
            now = levels.get(name, panel.params[0][2])
            step = min(TARGET_DB - rms, 20 * math.log10(PEAK_MAX / max(peak, 1e-6)))
            step = max(step, min(TARGET_DB - rms, FLOOR_DB - float(parts[4])))
            levels[name] = round(max(-30.0, min(6.0, now + step)), 1)
        levels_file.write_text(json.dumps(levels, indent=1) + "\n")
    names = [n for n, _ in PROGRAMS]
    assert len(set(names)) == len(names)
    out = ["// Written by tools/bank.py: do not edit.", "#pragma once", '#include "mz_params.h"', "namespace mz {",
           "struct BankValue { int id; float value; };", "struct BankProgram { const char* name; int count; BankValue values[64]; };",
           "static const BankProgram factoryBank[] = {"]
    for name, v in PROGRAMS:
        v = dict(v)
        if name in levels:
            v["volume"] = levels[name]
        for k, x in v.items():
            _, _, _, lo, hi, _, _, _, _ = panel.params[panel.ID[k]]
            assert lo <= x <= hi, (name, k, x)
        assert len(v) <= 64 and len(name) <= 24, name
        items = ", ".join("{k%s, %gf}" % (k, x) if isinstance(x, float) and x != int(x) else "{k%s, %d}" % (k, x)
                          for k, x in v.items())
        out.append('    {"%s", %d, {%s}},' % (name, len(v), items))
    out += ["};", "}"]
    (root / "src/mz_bank.h").write_text("\n".join(out) + "\n")
    print("bank: %d programs%s" % (len(PROGRAMS), "" if levels else " (not levelled yet)"))


if __name__ == "__main__":
    main()

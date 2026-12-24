// GreasyCratez Malletz: marimba, xylophone, vibraphone and their relatives, worked out as vibrating bars. SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
//
// Signal flow (the bars are src/mz_bars.h, the player's hands are src/mz_player.h, the effects are src/mz_fx.h):
//   MIDI, or a finger on the bars of the PLAY page -> hands (sticking, rolls, Weave's two players) -> strokes
//   -> bars (up to 24): eight vibrations each, pushed by a mallet, blended between Bar A and Bar B, with a tuned tube, a buzzing
//   membrane, a motor, a bow and Halo, a soft pad -> box and rattle
//   -> drive -> bass / treble -> squeeze -> chorus -> echo -> lo-fi -> room -> width -> volume -> out.
//
// Parameters (the list, order and ids live in tools/panel.py, which writes src/mz_params.h; never reorder them):
//   0 Volume (the MPC nudges parameter 0 on every load, so it is the harmless one), then the pages in order: PLAY, BAR, TUBE,
//   ROLL, WEAVE, KEYS, COLOUR, SPACE. After the sound: Finger X / Y (where the screen is touched) and one lamp for each of the
//   twenty bars on the screen (how hard it rings, worked out about twelve times a second and reported only when the picture
//   changes, never in the two seconds after a load). Last: the standard MPE settings.
//   MPE: every note bends by itself, Press rolls it (faster and louder the harder you press), Slide moves the place where the
//   mallet lands. Without MPE, aftertouch and CC74 do the same for the whole keyboard.
//
// Realtime: no allocation, locks, files or logging in process(). Everything is built in the constructor and prepare().
#include "mz_bars.h"
#include "mz_player.h"
#include "mz_fx.h"
#include "mz_params.h"
#include "mz_bank.h"
#include "dsp/mpe.h"
#include "gc_preset_report.h"

#include <memory>

using namespace mz;

class Malletz : public mpc::Plugin {
    std::unique_ptr<Bars> bars;
    std::unique_ptr<Player> player;
    std::unique_ptr<Fx> fx;
    FxSet set_;
    mpc::dsp::MpeInput mpeIn;
    bool mpeOn = false, pressOn = true, slideOn = true;
    std::atomic<bool> clear{true};
    float sr = 44100.0f, wheel = 0, bendRange = 2;
    bool wheelMoved = false, pedal[16] = {};
    float bendIn[16] = {}, pressIn[16] = {}, slideIn[16] = {};
    // the finger
    float fx0 = 0, fy0 = 0; int fingerWait = 0, fingerQuiet = 1 << 28, fingerBar = -1;
    // the lamps
    int shown[kLights], liveClock = 0, liveQuiet = 0;
    int tuned = -1;

    static mpc::PluginInfo infoForHost() {
        mpc::PluginInfo i;
        i.name = "Malletz";
        i.vendor = "GreasyCratez";
        i.isInstrument = true;
        i.uniqueId = MPC_FOURCC('M', 'l', 't', 'z');     // == "uid" in plugin.json
        i.version = 1010;                               // 0.1.1 = X*10000 + Y*1000 + Z*10
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 441000;
        return i;
    }
    static int pick(float x, int n) { return std::min(n - 1, std::max(0, int(x + 0.5f))); }
    static int whole(float x) { return int(std::floor(x + 0.5f)); }

    // Every key goes to the nearest step of the scale, counted from Key. Two keys may share a step.
    void tuning(int type, int key) {
        if (tuned == type * 12 + key) return;
        tuned = type * 12 + key;
        static const float just[] = {0, 111.7f, 203.9f, 315.6f, 386.3f, 498.0f, 590.2f, 702.0f, 813.7f, 884.4f, 1017.6f, 1088.3f, 1200};
        static const float seven[] = {0, 171.4f, 342.9f, 514.3f, 685.7f, 857.1f, 1028.6f, 1200};
        static const float slendro[] = {0, 236, 480, 716, 958, 1200};          // five near-equal steps; every set of bars differs
        static const float pelog[] = {0, 120, 270, 540, 670, 785, 950, 1200};
        static const float mbira[] = {0, 195, 350, 515, 695, 865, 1035, 1200};
        const float* t = nullptr; int n = 0;
        switch (type) {
            case 1: t = just; n = 13; break;
            case 2: t = seven; n = 8; break;
            case 3: t = slendro; n = 6; break;
            case 4: t = pelog; n = 8; break;
            case 5: t = mbira; n = 8; break;
            default: break;
        }
        for (int s = 0; s < 12; s++) {
            float best = 1e9f, c = 0;
            for (int j = 0; j < n; j++) if (std::fabs(t[j] - 100.0f * s) < best) { best = std::fabs(t[j] - 100.0f * s); c = t[j] - 100.0f * s; }
            bars->ctl.cents[(s + key) % 12] = c;
        }
    }

    // ---- parameters -> settings, once a block ------------------------------------------------------------------
    void derive(const float* p, float bpm) {
        auto pc = [&](int k) { return p[k] * 0.01f; };
        Ctl& c = bars->ctl;
        Hands& h = player->set;
        FxSet& f = set_;
        c.sr = f.sr = sr;
        const int wh = pick(p[kwheel], 6);
        const float w = wheelMoved ? wheel : 0.0f;
        c.kindA = pick(p[kbara], NKINDS); c.kindB = pick(p[kbarb], NKINDS);
        c.motor = sat(pc(kmotor) + (wh == 0 ? w : 0)); c.morph = sat(pc(kmorph) + (wh == 1 ? w : 0));
        c.hard = sat(pc(khard) + (wh == 2 ? w : 0)); c.bow = sat(pc(kbow) + (wh == 4 ? w : 0));
        c.strike = pc(kstrike); c.ring = pc(kring);
        c.over = pc(kover); c.oring = pc(koring); c.warp = pc(kwarp); c.dead = pc(kdead);
        c.weight = pc(kweight); c.stick = pc(kstick); c.touch = pc(ktouch); c.mlevel = pc(kmlevel);
        c.mtouch = pc(kmtouch); c.mkey = pc(kmkey); c.human = pc(khuman); c.ptouch = pc(kptouch);
        c.bswell = pc(kbswell); c.bgrit = pc(kbgrit); c.bedge = pc(kbedge);
        c.tube = pc(ktube); c.ttune = p[kttune]; c.tring = pc(ktring);
        c.buzz = pc(kbuzz); c.bpoint = pc(kbpoint); c.btone = pc(kbtone); c.bgrain = pc(kbgrain);
        c.box = pc(kbox); c.bsize = pc(kbsize); c.rattle = pc(krattle); c.rtone = pc(krtone);
        static const float mb[] = {0, 4, 2, 1, 0.75f, 0.5f, 1.0f / 3, 0.25f};          // beats a turn
        const int ms = pick(p[kmsync], 8);
        c.motorHz = ms ? bpm / (60.0f * mb[ms]) : p[kmspeed]; c.fans = pc(kfans);
        c.hdamp = pc(khdamp); c.release = pc(krelease); c.dyn = pc(kdyn);
        c.age = pc(kage); c.serial = whole(p[kserial]); c.spread = pc(kspread); c.trans = whole(p[ktrans]); c.tune = p[ktune];
        tuning(pick(p[ktuning], 6), pick(p[kkey], 12));
        c.halo = pc(khalo); c.hswell = pc(khswell); c.hshade = pc(khshade); c.hoct = pick(p[khoct], 3) - 1;
        const float br = float(whole(p[kbend]));
        if (br != bendRange) { bendRange = br; express(); }

        h.roll = pick(p[kroll], 3); h.style = pick(p[krstyle], 5); h.sync = pick(p[krsync], 8);
        h.rate = p[krrate] * (wh == 3 ? std::exp2(1.5f * w) : 1.0f);
        h.swell = pc(krswell); h.loose = pc(krloose); h.level = pc(krlevel); h.press = pc(krpress);
        h.flam = p[kflam]; h.ripple = p[kripple]; h.curve = pc(kcurve);
        const bool weave = p[kweave] > 0.5f, latch = weave && p[klatch] > 0.5f;
        if (weave != h.weave || latch != h.latch) { h.weave = weave; h.latch = latch; player->rechord(); }
        h.pat = pick(p[kwpat], 12); h.wrate = pick(p[kwrate], 6); h.oct = 1 + pick(p[kwoct] - 1, 3);
        h.partner = pick(p[kpartner], 4); h.voice = pick(p[kpvoice], 5); h.shift = whole(p[kpshift]); h.drift = p[kpdrift];
        h.swing = pc(kswing); h.accent = pc(kaccent); h.rests = pc(krests);
        h.plevel = dB(p[kplevel]); h.phard = pc(kphard); h.stage = pc(kstage);

        f.drive = pc(kdrive); f.bassDb = p[kbass]; f.trebleDb = p[ktreble]; f.squeeze = pc(ksqueeze);
        f.cMix = pc(kcmix); f.cType = pick(p[kctype], 5); f.cHz = p[kcrate]; f.cDepth = pc(kcdepth);
        f.lofi = pc(klofi); f.hcut = p[khcut]; f.wow = pc(kwow); f.dust = pc(kdust);
        f.bits = pc(kbits); f.rate = pc(ksrate); f.tape = pc(ktape); f.hiss = pc(khiss);
        f.flutter = 0.7f * f.wow; f.warp = 0.4f * f.wow; f.drops = 0.4f * f.wow;          // one Wow knob: a tired machine is tired all over
        f.lcut = 90; f.mono = 0.5f; f.hum = 0; f.alias = 0.4f; f.pump = 0;
        static const float eb[] = {0.25f, 1.0f / 3, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f};
        const int et = pick(p[ketime], 9);
        f.eMix = pc(kemix); f.eTape = et == 8; f.eSamples = (et < 7 ? eb[et] * 60.0f / bpm : et == 7 ? 0.105f : 0.34f) * sr;
        f.eFb = pc(kefb); f.eTone = pc(ketone);
        f.rMix = pc(krmix); f.rSize = pc(krsize); f.rDamp = pc(krdamp); f.air = pc(kair);
        f.width = pc(kwidth); f.volume = dB(p[kvolume]);
    }

    // ---- MIDI --------------------------------------------------------------------------------------------------
    void express() {                                  // what every channel says -> the bars
        for (int c = 0; c < 16; c++) {
            Expr& e = bars->expr[c];
            if (mpeOn) {
                e.bend = mpeIn.bendSemitones(c) + mpeIn.masterBend() * bendRange;
                e.press = pressOn ? std::max(mpeIn.pressure(c), mpeIn.masterPressure()) : 0.0f;
                e.slide = slideOn ? clampf(mpeIn.slide(c) * 2.0f - 1.0f, -1.0f, 1.0f) : 0.0f;
                if (std::fabs(e.slide) < 0.02f) e.slide = 0;
            } else { e.bend = bendIn[c] * bendRange; e.press = pressIn[c]; e.slide = slideIn[c]; }
        }
    }
    void controllersHome() {
        for (int c = 0; c < 16; c++) { bendIn[c] = pressIn[c] = slideIn[c] = 0; pedal[c] = false; }
        mpeIn.reset();
        express();
    }
    int pedalOf(int ch) const { return mpeOn ? mpeIn.settings().masterChannel() : ch; }
    void midi(const mpc::MidiEvent& e) {
        const int ch = e.channel();
        if (mpeIn.handle(e)) { express(); return; }
        if (e.isNoteOn()) { player->noteOn(ch, e.note() & 127, float(e.velocity()) / 127.0f, 0); return; }
        if (e.isNoteOff()) { player->noteOff(ch, e.note() & 127, pedal[pedalOf(ch)]); return; }
        if (e.isPitchBend()) { bendIn[ch] = float(e.pitchBend()) / 8192.0f; express(); return; }
        if (e.isAftertouch()) { pressIn[ch] = float(e.data[1]) / 127.0f; express(); return; }
        if (!e.isController()) return;
        const int cc = e.controller(), v = e.controllerValue();
        if (cc == 1) { wheel = float(v) / 127.0f; wheelMoved = true; }
        else if (cc == 74) { slideIn[ch] = v == 64 ? 0.0f : clampf(float(v) / 63.5f - 1.0f, -1.0f, 1.0f); express(); }
        else if (cc == 64) {
            const int k = pedalOf(ch);
            const bool was = pedal[k]; pedal[k] = v >= 64;
            if (was && !pedal[k]) player->pedalUp(ch, mpeOn);
        }
        else if (cc == 121) { wheel = 0; wheelMoved = false; bendIn[ch] = pressIn[ch] = slideIn[ch] = 0; if (pedal[pedalOf(ch)]) { pedal[pedalOf(ch)] = false; player->pedalUp(ch, mpeOn); } express(); }
        else if (cc == 120 || cc == 123) player->allOff(ch, mpeOn, cc == 120);
    }

    // ---- the screen --------------------------------------------------------------------------------------------
    // The pad sends X, then Y, sometimes a block apart, and nothing when the finger lifts. So: wait a few milliseconds for both;
    // a new bar is a stroke (sliding across them is a glissando); the same bar again after a rest is a new tap.
    void finger(const float* p, int frames) {
        fingerQuiet = std::min(1 << 28, fingerQuiet + frames);
        const float x = p[kpadx], y = p[kpady];
        if (liveQuiet > 0 && std::fabs(x - fx0) + std::fabs(y - fy0) < 0.002f) { fx0 = x; fy0 = y; }     // after a load the MPC writes our own values back, rounded
        if (x != fx0 || y != fy0) {
            fx0 = x; fy0 = y;
            if (fingerQuiet > int(0.13f * sr)) fingerBar = -1;
            fingerQuiet = 0;
            if (fingerWait <= 0) fingerWait = int(0.006f * sr);
        }
        if (fingerWait <= 0) return;
        if ((fingerWait -= frames) > 0) return;
        int hit = -1;                                 // the sharps lie on top
        for (int i = kLights - 1; i >= 0 && hit < 0; i--) {
            const ScreenBar& b = screenBar[i];
            if (x >= b.x0 - 0.004f && x <= b.x1 + 0.004f && y >= b.y0 && y <= b.y1) hit = i;
        }
        if (hit < 0 || hit == fingerBar) return;
        fingerBar = hit;
        const ScreenBar& b = screenBar[hit];
        const float v = (y - b.y0) / (b.y1 - b.y0);
        player->touch(screenNote(hit, p), 0.78f, std::fabs(2 * v - 1), 0);
    }
    static int screenNote(int bar, const float* p) { return 60 + screenBar[bar].semi + 12 * whole(p[kbaroct]); }
    void show(const float* p, int frames) {
        if (liveQuiet > 0) { liveQuiet -= frames; return; }
        if ((liveClock -= frames) > 0) return;
        liveClock = int(sr / 12);
        float amp[kLights] = {};
        const int base = 60 + 12 * whole(p[kbaroct]);
        for (const Bar& b : bars->bar) {
            if (!b.on) continue;
            int s = b.note - base;                    // notes the screen has no bar for light the same bar in another octave
            while (s < 0) s += 12;
            while (s > 19) s -= 12;
            for (int i = 0; i < kLights; i++)
                if (screenBar[i].semi == s) amp[i] = std::max(amp[i], std::sqrt(b.energy) + (b.down ? 0.5f * b.bowEnv * bars->ctl.bow * b.level : 0.0f));
        }
        static const float up[kLevels] = {0, 0.012f, 0.07f, 0.22f};
        int told = 0;
        for (int i = 0; i < kLights && told < 8; i++) {
            int lv = 0;
            for (int j = 1; j < kLevels; j++) if (amp[i] > up[j] * (shown[i] >= j ? 0.75f : 1.0f)) lv = j;     // a little slack so it does not flicker
            const float value = float(lv) / float(kLevels - 1);
            if (lv == shown[i] && std::fabs(get(kl00 + i) - value) < 1e-4f) continue;
            shown[i] = lv; told++;
            set(kl00 + i, value);
            notifyHostParameterChanged(kl00 + i);
        }
    }

  public:
    Malletz() : mpc::Plugin(infoForHost()), bars(std::make_unique<Bars>()), player(std::make_unique<Player>(*bars)), fx(std::make_unique<Fx>()) {
        std::vector<float> seed(Count);
        for (int j = 0; j < Count; j++) {
            auto d = descriptor(j);
            if (j >= kSound) d.automatable = false;
            addParam(d);
            seed[j] = d.def;
        }
        for (const auto& program : factoryBank) {
            std::vector<float> v = seed;
            for (int j = 0; j < program.count; j++) v[program.values[j].id] = program.values[j].value;
            addProgram(program.name, v);              // stops before the MPE settings
        }
        std::fill(shown, shown + kLights, -1);
        bars->reset(sr); player->reset(); fx->reset(sr);
        enableMpe();                                  // last, always. Press and Slide go to fixed places: the roll, the strike point
    }

    bool formatValue(int index, float value, std::string& out) override {
        if (index >= Count) return false;
        if (index >= kSound) { out.clear(); return true; }               // the finger and the lamps: no text
        char b[32];
        const int n = whole(value);
        auto say = [&](const char* s) { out = s; return true; };
        auto two = [&](const char* lo, const char* hi, const char* mid) {
            if (n == 0) return say(mid);
            std::snprintf(b, sizeof b, "%s %d", n < 0 ? lo : hi, std::abs(n)); return say(b);
        };
        auto word = [&](const char* s) { std::snprintf(b, sizeof b, "%s %d", s, n); return say(b); };
        switch (index) {
            case kmorph: if (n <= 0) return say("Bar A"); if (n >= 100) return say("Bar B"); break;
            case khard: return word(n < 20 ? "Yarn" : n < 40 ? "Cord" : n < 60 ? "Rubber" : n < 80 ? "Wood" : "Brass");
            case kstrike: return word(n < 15 ? "Middle" : n < 42 ? "Off Mid" : n < 70 ? "Cord" : "End");
            case kring: case koring: return two("Short", "Long", "Stock");
            case kover: return two("Less", "More", "Stock");
            case kwarp: return two("Close", "Wide", "Stock");
            case kmtouch: case kmkey: return two("To A", "To B", "Off");
            case kptouch: return two("Middle", "End", "Off");
            case kphard: return two("Softer", "Harder", "Same");
            case krswell: return two("Fade", "Grow", "Even");
            case kcurve: return two("Light", "Heavy", "Even");
            case krelease: if (n >= 100) return say("Let Ring"); break;
            case kflam: case kripple: if (n <= 0) return say("Off"); break;
            case ktrans: std::snprintf(b, sizeof b, "%+d st", n); return say(n ? b : "0 st");
            case kbaroct: std::snprintf(b, sizeof b, "C%d", 4 + n); return say(b);
            case kpshift: std::snprintf(b, sizeof b, n == 1 ? "%d step" : "%d steps", n); return say(b);
            case kpdrift: if (value < 0.005f) return say("Locked"); break;
            case kbend: if (n == 0) return say("Off"); break;
            case khcut: if (value >= 1000) std::snprintf(b, sizeof b, "%.1f kHz", value * 0.001f); else std::snprintf(b, sizeof b, "%d Hz", n); return say(b);
            default: break;
        }
        const char* u = unitOf[index];
        if (!*u) return false;
        out = param(index).display(value) + " " + u;                     // the MPC shows only this text, so the unit goes in it
        return true;
    }
    void prepare(double, int) override { reset(); }
    void reset() override { clear.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1) return;
        float p[Count];
        for (int j = 0; j < Count; j++) {
            const float x = get(j);
            p[j] = std::isfinite(x) ? x : param(j).def;
        }
        const float rate = ctx.sampleRate >= 16000 && ctx.sampleRate <= 192000 ? float(ctx.sampleRate) : 44100.0f;
        const mpc::MpeSettings ms = mpe();
        const mpc::MpePerformance perf = mpePerformance();
        const bool was = mpeOn;
        mpeIn.setSettings(ms);
        mpeOn = ms.enabled; pressOn = perf.pressOn; slideOn = perf.slideOn;
        if (clear.exchange(false, std::memory_order_acq_rel) || sr != rate) {
            sr = rate;
            bars->reset(sr); player->reset(); fx->reset(sr);
            wheel = 0; wheelMoved = false; tuned = -1;
            controllersHome();
            fx0 = p[kpadx]; fy0 = p[kpady]; fingerWait = 0; fingerBar = -1; fingerQuiet = 1 << 28;       // a load is not a touch
            liveQuiet = int(2 * sr); std::fill(shown, shown + kLights, -1);
        } else if (was != mpeOn) {                    // the channels mean something else now
            player->allOff(0, true, false);
            controllersHome();
        }
        const auto& t = ctx.transport;
        double bpm = t.bpm;
        if (!t.tempoValid || !(bpm >= 20 && bpm <= 400)) bpm = 120;
        Song song;
        song.bpm = bpm; song.playing = t.playing && t.ppqValid && std::isfinite(t.ppqPos) && std::fabs(t.ppqPos) < 1e7;
        const double start = song.playing ? t.ppqPos : 0.0, perSample = bpm / (60.0 * sr);
        derive(p, float(bpm));
        finger(p, ctx.numFrames);
        int event = 0, done = 0;
        while (done < ctx.numFrames) {
            while (event < ctx.numMidiEvents && ctx.midi[event].sampleOffset <= done) midi(ctx.midi[event++]);
            int n = std::min(TICK, ctx.numFrames - done);
            if (event < ctx.numMidiEvents) n = std::min(n, std::max(1, ctx.midi[event].sampleOffset - done));
            song.beat = start + done * perSample;
            player->tick(n, song);
            float l[TICK], r[TICK];
            bars->render(l, r, n);
            fx->process(set_, l, r, n, bars->sounding > 0);
            for (int i = 0; i < n; i++) {
                ctx.outputs[0][done + i] = l[i];
                if (ctx.numOutputs > 1) ctx.outputs[1][done + i] = r[i];
            }
            done += n;
        }
        while (event < ctx.numMidiEvents) midi(ctx.midi[event++]);
        show(p, ctx.numFrames);
    }

    // for the probe
    Bars& engine() { return *bars; }
    Player& hands() { return *player; }
    Fx& effects() { return *fx; }
};
GC_PLUGIN_ENTRY(Malletz)

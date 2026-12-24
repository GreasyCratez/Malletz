// Malletz probe: runs the real plugin class with no host.   build/probe [bars|hands|parts|bank|stress|speed] [--wav]
// bars: tuning, ring by key, brightness by mallet and strike point, one loudness along the knobs, tube, buzz, motor, bow.
// hands: rolls, two players, tempo, MPE, the finger, the lamps. parts: every knob does something. bank: every program is
// audible, bounded, balanced and ends; writes build/levels0..3.txt for tools/bank.py --level. Then a random stress run and speed.
#define GC_PLUGIN_ENTRY(X)
#include "../src/Malletz.cpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using E = mpc::MidiEvent;
using Clock = std::chrono::steady_clock;

static void check(bool ok, const char* label) {
    if (!ok) { std::fflush(stdout); std::fprintf(stderr, "FAIL %s\n", label); std::exit(1); }
}
static Malletz* plugin;
static float L[512], R[512], *out[] = {L, R};
static double rate = 44100, spent = 0;
static long rendered = 0;
static std::vector<float> tape;
static bool record = false, rolling_ = false;
static double ppq = 0, tempo = 120;

static void block(int n, std::initializer_list<E> events = {}) {
    mpc::ProcessContext c;
    c.outputs = out; c.numOutputs = 2; c.numFrames = n;
    c.midi = events.begin(); c.numMidiEvents = int(events.size());
    c.sampleRate = rate;
    c.transport.valid = c.transport.tempoValid = c.transport.ppqValid = true; c.transport.playing = rolling_; c.transport.bpm = tempo; c.transport.ppqPos = ppq;
    if (rolling_) ppq += n * tempo / (60 * rate);
    auto start = Clock::now();
    plugin->process(c);
    spent += std::chrono::duration<double>(Clock::now() - start).count();
    rendered += n;
    for (int j = 0; j < n; j++) {
        check(std::isfinite(L[j]) && std::isfinite(R[j]), "finite");
        check(std::fabs(L[j]) <= 1.0f && std::fabs(R[j]) <= 1.0f, "bounded");
        if (record) { tape.push_back(L[j]); tape.push_back(R[j]); }
    }
}
static void run(double seconds) { for (int s = 0; s < int(seconds * rate); s += 128) block(128); }
static void fresh(int program) {
    delete plugin;
    plugin = new Malletz();
    plugin->prepare(rate, 512);
    plugin->setProgram(program);
    plugin->reset();
}
static void setp(int id, float v) { plugin->set(id, v); }
static void wav(const char* path) {
    FILE* f = std::fopen(path, "wb");
    check(f, "wav file");
    uint32_t bytes = uint32_t(tape.size() * 2), sr = uint32_t(rate);
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 4, 1, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 8, 1, f); u32(16); u16(1); u16(2);
    u32(sr); u32(sr * 4); u16(4); u16(16); std::fwrite("data", 4, 1, f); u32(bytes);
    for (float s : tape) { int16_t v = int16_t(std::lround(clampf(s, -1, 1) * 32767)); std::fwrite(&v, 2, 1, f); }
    std::fclose(f);
}
[[maybe_unused]] static int programCalled(const char* name) {
    for (int i = 0; i < plugin->numPrograms(); i++)
        if (!std::strcmp(plugin->programName(i), name)) return i;
    check(false, name);
    return 0;
}
static std::vector<double> capture(int N, const float* ch = L) {
    std::vector<double> x(N);
    for (int s = 0; s < N; s += 128) { block(128); for (int i = 0; i < 128; i++) x[s + i] = ch[i]; }
    return x;
}
static double power(const std::vector<double>& x, double hz) {       // Blackman-Harris window, one DFT bin
    const double pi = 3.14159265358979323846;
    int N = int(x.size());
    double re = 0, im = 0, w = 2 * pi * hz / rate;
    for (int i = 0; i < N; i++) {
        double a = 2 * pi * i / N, v = x[i] * (0.35875 - 0.48829 * std::cos(a) + 0.14128 * std::cos(2 * a) - 0.01168 * std::cos(3 * a));
        re += v * std::cos(w * i); im -= v * std::sin(w * i);
    }
    return re * re + im * im;
}
static double pdB(double p) { return 10 * std::log10(p + 1e-30); }
static double rms(const std::vector<double>& x, int a, int b) { double s = 0; for (int i = a; i < b; i++) s += x[i] * x[i]; return std::sqrt(s / std::max(1, b - a)); }

static constexpr int SHARES = 4;                             // bank and parts can be split: bank0 .. bank3
static void bank(bool save, int share) {
    char file[40]; std::snprintf(file, sizeof file, "build/levels%d.txt", share);
    FILE* lv = std::fopen(file, "w");
    check(lv, file);
    int count = plugin->numPrograms();
    for (int pr = share; pr < count; pr += SHARES) {
        fresh(pr);
        run(2.2);                                            // the two seconds after a load
        record = save; tape.clear();
        block(128, {E::noteOn(0, 43, 100), E::noteOn(0, 60, 100), E::noteOn(0, 64, 96), E::noteOn(0, 67, 104), E::noteOn(0, 72, 110)});
        double sl = 0, sr2 = 0, peak = 0, near200 = 0, loud = 0; long n = 0;   // loud: the loudest fifth of a second, so short notes count too
        for (int s = 0; s < int(3 * rate); s += 128) {
            if (s) block(128);                                   // the first turn looks at the block the chord starts in
            double e = 0; for (int i = 0; i < 128; i++) e += 0.5 * (L[i] * L[i] + R[i] * R[i]);
            near200 += (e / 128 - near200) * 128 / (0.1 * rate); loud = std::max(loud, near200);
            for (int i = 0; i < 128; i++) { sl += L[i] * L[i]; sr2 += R[i] * R[i]; peak = std::max(peak, double(std::max(std::fabs(L[i]), std::fabs(R[i])))); n++; }
        }
        block(128, {E::noteOff(0, 43), E::noteOff(0, 60), E::noteOff(0, 64), E::noteOff(0, 67), E::noteOff(0, 72)});
        block(128, {E::cc(0, 64, 127), E::cc(0, 64, 0)});
        run(16);
        double tail = 0;
        for (int i = 0; i < 128; i++) tail = std::max(tail, double(std::fabs(L[i])));
        double l = pdB(sl / n), r = pdB(sr2 / n), both = pdB((sl + sr2) / (2 * n));
        std::printf("program %2d %-18s %6.1f dB rms, loudest %6.1f dB, peak %.2f, L-R %+.1f dB\n", pr, plugin->programName(pr), both, pdB(loud), peak, l - r);
        std::fprintf(lv, "LEVEL\t%s\t%.2f\t%.4f\t%.2f\n", plugin->programName(pr), both, peak, pdB(loud));
        check(both > -45, "a program is audible");
        check(std::fabs(l - r) < 4, "a program is balanced");
        check(tail < 4e-3, "a program dies away after its keys are up");
        if (save) { char path[160]; std::snprintf(path, sizeof path, "build/demo/%02d %s.wav", pr, plugin->programName(pr)); wav(path); record = false; }
    }
    std::fclose(lv);
}

static void stress() {
    Rng rng;
    for (double sr : {44100.0, 48000.0, 96000.0}) {
        rate = sr;
        fresh(0);
        int held[8] = {0};
        for (int b = 0; b < 2500; b++) {
            if (rng.uni() < 0.3f)
                for (int k = 0; k < 6; k++) {
                    int j = int(rng.uni() * (kSound + 2));
                    const auto& d = plugin->param(j);
                    setp(j, d.min + (d.max - d.min) * rng.uni());
                }
            if (rng.uni() < 0.02f) plugin->setProgram(int(rng.uni() * plugin->numPrograms()));
            if (rng.uni() < 0.02f) plugin->set(plugin->numParams() - 7, rng.uni() < 0.5f ? 1.0f : 0.0f);      // MPE On
            rolling_ = b % 700 > 300; tempo = 60 + b % 180;
            int slot = int(rng.uni() * 8), n = 1 + int(rng.uni() * rng.uni() * 511);
            E ev[3]; int ne = 0;
            if (rng.uni() < 0.4f) {
                if (held[slot]) { ev[ne++] = E::noteOff(slot % 3, held[slot], 0); held[slot] = 0; }
                else { held[slot] = 20 + int(rng.uni() * 90); ev[ne++] = E::noteOn(slot % 3, held[slot], 1 + int(rng.uni() * 126), int(rng.uni() * n)); }
            }
            if (rng.uni() < 0.1f) ev[ne++] = E::cc(0, rng.uni() < 0.4f ? 1 : rng.uni() < 0.5f ? 74 : 64, int(rng.uni() * 127), n - 1);
            if (rng.uni() < 0.05f) { E e; e.size = 3; e.data[0] = uint8_t((rng.uni() < 0.5f ? 0xE0 : 0xD0) + int(rng.uni() * 3)); e.data[1] = uint8_t(rng.uni() * 127); e.data[2] = uint8_t(rng.uni() * 127); e.sampleOffset = 0; ev[ne++] = e; }
            std::sort(ev, ev + ne, [](const E& a, const E& b2) { return a.sampleOffset < b2.sampleOffset; });
            mpc::ProcessContext c;
            c.transport.valid = c.transport.tempoValid = c.transport.ppqValid = true; c.transport.playing = rolling_; c.transport.bpm = tempo; c.transport.ppqPos = ppq; ppq += n * tempo / (60 * rate);
            c.outputs = out; c.numOutputs = 2; c.numFrames = n; c.midi = ev; c.numMidiEvents = ne; c.sampleRate = rate;
            plugin->process(c);
            for (int j = 0; j < n; j++) check(std::isfinite(L[j]) && std::isfinite(R[j]) && std::fabs(L[j]) <= 1 && std::fabs(R[j]) <= 1, "stress: finite and bounded");
        }
    }
    rate = 44100; rolling_ = false; tempo = 120; ppq = 0;
    std::printf("stress: random knobs, programs and notes at 44.1, 48 and 96 kHz, blocks of 1 to 512: fine\n");
}


static const char* BARNAME[] = {"Marimba", "Xylophone", "Balafon", "Log Drum", "Bamboo", "Vibraphone", "Glockenspiel", "Celeste", "Kalimba", "Music Box", "Steel Pan", "Gong Chime", "Tubular Bell", "Glass", "Stone"};
// One bar alone: no age, no human hand, no box, drive, room or spread; Bar A only.
static void bare(int kind, double morph = 0) {
    fresh(0);
    for (int k : {kage, khuman, kbox, kdrive, ksqueeze, krmix, kspread, kstick, kweight, krloose}) setp(k, 0);
    setp(kbara, float(kind)); setp(kmorph, float(morph)); setp(kvolume, -12);
}
static double noteHz(double note) { return 440 * std::pow(2.0, (note - 69) / 12.0); }
static double centsOff(const std::vector<double>& x, double want, double range = 30) {
    double best = -1e9, at = 0;
    for (double c = -range; c <= range; c += 1) { double p = power(x, want * std::pow(2, c / 1200)); if (p > best) { best = p; at = c; } }
    return at;
}
static double level(double seconds = 0.4) { auto x = capture(int(seconds * rate / 128) * 128); return 20 * std::log10(rms(x, 0, int(x.size())) + 1e-12); }
static double bright(const std::vector<double>& x) {          // the middle of the spectrum's weight, in Hz (first difference against level)
    double d = 0, s = 0;
    for (size_t i = 1; i < x.size(); i++) { d += (x[i] - x[i - 1]) * (x[i] - x[i - 1]); s += x[i] * x[i]; }
    return rate / 3.14159265 * std::asin(std::min(1.0, 0.5 * std::sqrt(d / (s + 1e-30))));
}
static std::vector<double> hit(int note, int vel, int samples = 16384) {
    std::vector<double> x; block(128, {E::noteOn(0, note, vel)});
    for (int i = 0; i < 128; i++) x.push_back(L[i]);
    auto y = capture(samples / 128 * 128); x.insert(x.end(), y.begin(), y.end());
    return x;
}

static void tuning() {
    int worst = 0;
    for (int k = 0; k < NKINDS; k++)
        for (int note : {48, 60, 72, 84}) {
            bare(k); setp(ktube, 0); block(128, {E::noteOn(0, note, 90)});
            auto x = capture(16384);
            int c = int(centsOff(x, noteHz(note) ));
            worst = std::max(worst, std::abs(c));
            if (std::abs(c) > 6) std::printf("  %s note %d: %+d cents\n", BARNAME[k], note, c);
        }
    std::printf("tuning: fifteen bars at C3, C4, C5, C6: worst %d cents\n", worst);
    check(worst <= 6, "in tune");
    bare(5); setp(ktuning, 2); auto x = (block(128, {E::noteOn(0, 62, 90)}), capture(16384));
    std::printf("tuning: Seven Equal, second step: %+.0f cents against 171\n", centsOff(x, noteHz(60) * std::pow(2, 171.4 / 1200)));
    check(std::fabs(centsOff(x, noteHz(60) * std::pow(2, 171.4 / 1200))) <= 3, "Seven Equal");
}
static void ringing() {
    std::printf("ring: seconds to fall 20 dB, at C2 C3 C4 C5 C6 (key held, tubes at the default)\n");
    for (int k = 0; k < NKINDS; k++) {
        std::printf("  %-13s", BARNAME[k]);
        for (int note : {36, 48, 60, 72, 84}) {
            bare(k); block(128, {E::noteOn(0, note, 90)}); run(0.02);
            double a = -200, t = 0;
            for (; t < 12; t += 0.05) { double v = level(0.05); a = std::max(a, v); if (v < a - 20) break; }
            std::printf(" %5.2f", t);
        }
        std::printf("\n");
    }
    bare(5); setp(krelease, 40); block(128, {E::noteOn(0, 60, 90)}); run(0.3); double a = level(0.05);
    block(128, {E::noteOff(0, 60)}); run(1.0); double b = level(0.05);
    std::printf("release 40: %.1f dB a second after the key is up\n", b - a); check(b < a - 25, "the damper stops the bar");
    bare(5); setp(krelease, 40); block(128, {E::cc(0, 64, 127), E::noteOn(0, 60, 90)}); run(0.3); a = level(0.05);
    block(128, {E::noteOff(0, 60)}); run(1.0); b = level(0.05); check(b > a - 12, "the pedal holds it");
    block(128, {E::cc(0, 64, 0)}); run(1.0); check(level(0.05) < b - 20, "and lets it go");
    bare(5); setp(krelease, 100); block(128, {E::noteOn(0, 60, 90)}); run(0.3); a = level(0.05);
    block(128, {E::noteOff(0, 60)}); run(1.0); check(level(0.05) > a - 12, "Let Ring lets it ring");
    bare(5); setp(khdamp, 100); block(128, {E::noteOn(0, 60, 100)}); run(0.05); block(128, {E::noteOff(0, 60)}); run(0.1);
    block(128, {E::noteOn(0, 74, 1)}); run(0.5); check(level(0.05) < -45, "a new note stops the ringing one with Hand Damp");
}
static void mallets() {
    std::printf("mallet: brightness in Hz and level in dB at C4, Mallet 0 25 50 75 100 | loudness by velocity 20 60 100 127\n");
    for (int k : {0, 1, 5, 6, 8, 13}) {
        std::printf("  %-13s", BARNAME[k]);
        double last = 0; bool up = true, even = true; double lo = 99, hi = -99;
        for (int h : {0, 25, 50, 75, 100}) {
            bare(k); setp(khard, float(h)); setp(ktouch, 0); auto x = hit(60, 90, 8192);
            double b = bright(x), v = 20 * std::log10(rms(x, 0, int(x.size())));
            std::printf(" %5.0f/%5.1f", b, v); up = up && b > last * 0.99; last = b; lo = std::min(lo, v); hi = std::max(hi, v);
        }
        even = hi - lo < 7;
        std::printf(" |");
        double was = -200; bool louder = true;
        for (int v : {20, 60, 100, 127}) { bare(k); auto x = hit(60, v, 8192); double d = 20 * std::log10(rms(x, 0, int(x.size()))); std::printf(" %5.1f", d); louder = louder && d > was; was = d; }
        std::printf("\n");
        check(up, "a harder mallet is brighter"); check(even, "one loudness whatever the mallet"); check(louder, "harder is louder");
    }
    std::printf("strike point: level of the fundamental and brightness, Marimba C4, 0 25 55 100:");
    for (int s : {0, 25, 55, 100}) { bare(0); setp(kstrike, float(s)); auto x = hit(60, 90, 16384); std::printf("  %.1f dB/%.0f Hz", pdB(power(x, noteHz(60))) - 80, bright(x)); }
    std::printf("\n");
}
static void levels() {
    double lo = 99, hi = -99;
    std::printf("level of each bar (C4 hit, half a second):");
    for (int k = 0; k < NKINDS; k++) { bare(k); auto x = hit(60, 90, 22050); double v = 20 * std::log10(rms(x, 0, int(x.size()))); lo = std::min(lo, v); hi = std::max(hi, v); std::printf(" %.1f", v); }
    std::printf("\n");
    check(hi - lo < 11, "the bars are about as loud as each other");
    for (int m : {0, 25, 50, 75, 100}) { bare(0, m); auto x = hit(60, 90, 22050); std::printf("  morph %d: %.1f dB\n", m, 20 * std::log10(rms(x, 0, int(x.size())))); }
    std::printf("level by key, Marimba:"); for (int n = 36; n <= 96; n += 12) { bare(0); auto x = hit(n, 90, 22050); std::printf(" %.1f", 20 * std::log10(rms(x, 0, int(x.size())))); } std::printf("\n");
    // turning knobs on a ringing chord must not click
    for (int k : {kmorph, khard, kstrike, kmotor, ktube, kttune, kbuzz, kring, kbox, krelease, khalo, kbow}) {
        bare(5); setp(ktube, 60); block(128, {E::noteOn(0, 48, 100), E::noteOn(0, 55, 100)}); run(0.5);
        const auto& d = plugin->param(k); float last = L[127]; double jump = 0;
        for (int s = 0; s <= 300; s++) { setp(k, d.min + (d.max - d.min) * s / 300.0f); block(64); for (int i = 0; i < 64; i++) { jump = std::max(jump, double(std::fabs(L[i] - last))); last = L[i]; } }
        if (jump > 0.05) std::printf("  step %.3f turning %s\n", jump, d.name.c_str());
        check(jump < 0.08, "no clicks when a knob moves");
    }
}
static void extras() {
    // tube: louder, and off the note the bar rings longer
    double lv[3], tail[3]; int i = 0;
    for (auto t : {std::pair<int, int>{0, 0}, {100, 0}, {100, 60}}) { bare(0); setp(ktube, float(t.first)); setp(kttune, float(t.second)); block(128, {E::noteOn(0, 48, 90)}); lv[i] = level(0.3); run(0.9); tail[i++] = level(0.1); }
    std::printf("tube: off %.1f, on %.1f, detuned %.1f dB; a second later %.1f, %.1f, %.1f\n", lv[0], lv[1], lv[2], tail[0], tail[1], tail[2]);
    check(lv[1] > lv[0] + 2, "a tube makes the bar louder"); check(tail[2] - lv[2] > tail[1] - lv[1], "a detuned tube lets it ring");
    // buzz: only when played hard
    double add[2]; i = 0;
    for (int v : {25, 120}) { double e[2]; for (int z : {0, 80}) { bare(2); setp(ktube, 80); setp(kbuzz, float(z)); auto x = hit(48, v, 16384); e[z ? 1 : 0] = bright(x); } add[i++] = e[1] / e[0]; }
    std::printf("buzz: brightness grows by %.2f when soft, %.2f when hard\n", add[0], add[1]); check(add[1] > 1.15 && add[1] > add[0] * 1.1, "the membrane speaks when played hard");
    // motor
    bare(5); setp(kmotor, 100); setp(kmspeed, 5); setp(kfans, 0); block(128, {E::noteOn(0, 60, 100)}); run(0.4);
    double mn = 1e9, mx = 0; for (int s = 0; s < 30; s++) { auto x = capture(1280); double r = rms(x, 0, 1280); mn = std::min(mn, r); mx = std::max(mx, r); }
    std::printf("motor: swings %.1f dB\n", 20 * std::log10(mx / mn)); check(mx / mn > 2, "the motor turns");
    // bow: sings for as long as the key is down
    bare(5); setp(kbow, 70); setp(kbswell, 20); setp(kmlevel, 0); block(128, {E::noteOn(0, 60, 100)}); run(1.0); double a = level(0.3); run(6); double b = level(0.3);
    auto x = capture(16384); double c = centsOff(x, noteHz(60));
    block(128, {E::noteOff(0, 60)}); run(5); double off = level(0.3);
    std::printf("bow: %.1f dB after 1 s, %.1f after 7 s, %+.0f cents, %.1f five seconds after\n", a, b, c, off);
    check(std::fabs(a - b) < 3 && a > -45, "the bow keeps the bar singing"); check(std::fabs(c) < 5, "bowed in tune"); check(off < b - 8, "and stops with the key");
    // the room must not lean to one side: the purest, steadiest sound there is here, at a big room's setting
    double lean = 0, worstLean = 0, typical = 0; int notes = 0;
    for (int note = 40; note <= 84; note += 4, notes++) {
        bare(5); setp(krmix, 45); setp(krsize, 75); setp(kbow, 70); setp(kbswell, 5); block(128, {E::noteOn(0, note, 100)}); run(1);
        double sl = 0, sr2 = 0; for (int s = 0; s < 700; s++) { block(128); for (int k = 0; k < 128; k++) { sl += L[k] * L[k]; sr2 += R[k] * R[k]; } }
        const double d = pdB(sl) - pdB(sr2); lean += d; typical += std::fabs(d); worstLean = std::max(worstLean, std::fabs(d));
    }
    std::printf("room: left against right for %d bowed notes: %+.1f dB on average, %.1f dB for a typical note, %.1f dB at worst\n", notes, lean / notes, typical / notes, worstLean);
    check(std::fabs(lean / notes) < 1.0 && typical / notes < 2.5, "the room does not lean");
    // halo
    bare(0); setp(khalo, 60); block(128, {E::noteOn(0, 60, 100)}); run(4); a = level(0.3); block(128, {E::noteOff(0, 60)}); run(6); b = level(0.3);
    std::printf("halo: %.1f dB held, %.1f after\n", a, b); check(a > -50 && b < a - 30, "the halo holds and leaves");
}

// strokes the bars have been asked for: counted by the bars' own number
static unsigned strokes() { return plugin->engine().seq; }
static int inSeconds(double s) { unsigned a = strokes(); for (int i = 0; i < int(s * rate / 64); i++) block(64); return int(strokes() - a); }
static E press(int ch, int v) { E e; e.size = 2; e.data[0] = uint8_t(0xD0 | ch); e.data[1] = uint8_t(v); e.data[2] = 0; return e; }
static E bend(int ch, int v) { E e; e.size = 3; e.data[0] = uint8_t(0xE0 | ch); e.data[1] = uint8_t((v + 8192) & 127); e.data[2] = uint8_t((v + 8192) >> 7); return e; }

static void hands() {
    fresh(0); setp(kroll, 2); setp(krrate, 10); setp(krloose, 0);
    block(64, {E::noteOn(0, 60, 90)}); int n = inSeconds(3); std::printf("roll: Hold, 10 a second, one key: %d strokes in 3 s\n", n); check(n >= 28 && n <= 32, "roll speed");
    block(64, {E::noteOff(0, 60)}); check(inSeconds(1) <= 1, "the roll stops with the key");
    fresh(0); setp(kroll, 1); block(64, {E::noteOn(0, 60, 90)}); check(inSeconds(1) == 0, "Press: no roll without pressing");
    setp(krrate, 8); block(64, {press(0, 50)}); int soft = inSeconds(2); block(64, {press(0, 127)}); int hard = inSeconds(2);
    std::printf("roll: Press at 8 a second: %d strokes in 2 s pressed lightly, %d pressed hard\n", soft, hard); check(soft >= 14 && hard > soft * 1.3, "pressing rolls, harder is faster");
    block(64, {press(0, 0)}); check(inSeconds(1) <= 1, "letting go stops it");
    fresh(0); setp(kroll, 2); setp(krsync, 4); tempo = 120; ppq = 0; rolling_ = true; block(64, {E::noteOn(0, 60, 90)}); n = inSeconds(4);
    std::printf("roll: synced to 1/16 at 120: %d strokes in 4 s\n", n); check(n >= 31 && n <= 33, "roll in time"); rolling_ = false;
    for (int s = 0; s < 5; s++) { fresh(0); setp(kroll, 2); setp(krstyle, float(s)); block(64, {E::noteOn(0, 48, 90), E::noteOn(0, 55, 90), E::noteOn(0, 60, 90), E::noteOn(0, 64, 90)}); std::printf("  style %d, four keys: %d strokes in 2 s\n", s, inSeconds(2)); }
    fresh(0); setp(kflam, 40); unsigned a = strokes(); block(64, {E::noteOn(0, 60, 90)}); run(0.2); check(strokes() - a == 2, "a flam is two strokes");
    fresh(0); setp(kripple, 50); a = strokes(); block(64, {E::noteOn(0, 60, 90), E::noteOn(0, 64, 90), E::noteOn(0, 67, 90)}); unsigned first = strokes() - a; run(0.075); unsigned mid = strokes() - a; run(0.1);
    check(first == 1 && mid == 2 && strokes() - a == 3, "Ripple spreads a chord");
    fresh(0); setp(kripple, 60); a = strokes(); block(64, {E::noteOn(0, 60, 90), E::noteOn(0, 64, 90)}); block(64, {E::noteOff(0, 60), E::noteOff(0, 64)}); run(0.3); check(strokes() - a == 2, "a short tap still plays every stroke");

    // Weave: with Gaps the two players together fill every step of a dense line and never share one
    for (bool play : {false, true}) {
        fresh(0); rolling_ = play; ppq = 3.37; setp(kweave, 1); setp(kwpat, 0); setp(kpartner, 1); setp(kwrate, 3); setp(kaccent, 0);
        block(64, {E::noteOn(0, 48, 90), E::noteOn(0, 55, 90), E::noteOn(0, 60, 90)}); n = inSeconds(4);
        std::printf("weave: 1/16 at 120, %s: %d strokes in 4 s\n", play ? "song playing" : "song stopped", n); check(n >= 31 && n <= 33, "two players fill the line");
        if (play) {                                       // where the strokes fall
            double worst = 0; unsigned was = strokes();
            for (int i = 0; i < 4000; i++) { double at = ppq; block(16); if (strokes() != was) { was = strokes(); double g = at * 4; worst = std::max(worst, std::fabs(g - std::round(g)) / 4 * 60000 / tempo); } }
            std::printf("weave: farthest from the grid %.2f ms\n", worst); check(worst < 0.8, "on the grid");
        }
        block(64, {E::noteOff(0, 48), E::noteOff(0, 55), E::noteOff(0, 60)}); check(inSeconds(1) <= 1, "Weave stops with the keys");
    }
    rolling_ = false;
    for (int pt = 0; pt < 12; pt++) { std::printf("  pattern %2d:", pt); for (int pn = 0; pn < 4; pn++) { fresh(0); setp(kweave, 1); setp(kwpat, float(pt)); setp(kpartner, float(pn)); block(64, {E::noteOn(0, 48, 90), E::noteOn(0, 55, 90), E::noteOn(0, 60, 90)}); int k = inSeconds(3); std::printf(" %3d", k); check(k > 4, "a pattern plays"); } std::printf("\n"); }
    fresh(0); setp(kweave, 1); setp(klatch, 1); block(64, {E::noteOn(0, 60, 90)}); block(64, {E::noteOff(0, 60)}); check(inSeconds(1) > 3, "Latch keeps playing"); setp(klatch, 0); check(inSeconds(1) <= 1, "Latch off stops it");
    fresh(0); setp(kweave, 1); setp(kpartner, 2); setp(kpdrift, 4); setp(kwpat, 0); block(64, {E::noteOn(0, 60, 90), E::noteOn(0, 64, 90)}); n = inSeconds(10); std::printf("weave: Follow with Drift 4: %d strokes in 10 s (80 + 83)\n", n); check(n >= 160 && n <= 166, "Drift runs ahead");

    // MPE
    fresh(0); int on = -1; for (int j = 0; j < plugin->numParams(); j++) if (plugin->param(j).id == "mpe_on") on = j;
    check(on > 0, "MPE On is there"); setp(on, 1); for (int k : {kage, khuman, krmix, ktube}) setp(k, 0);
    setp(kbara, 5); setp(kroll, 0);
    block(64, {bend(1, 8191 * 7 / 48), E::noteOn(1, 60, 90), bend(2, 0), E::noteOn(2, 64, 90)}); auto x = capture(16384);
    std::printf("mpe: C4 bent 7 semitones: %+.0f cents; E4 on another channel: %+.0f cents\n", centsOff(x, noteHz(67)), centsOff(x, noteHz(64)));
    check(std::fabs(centsOff(x, noteHz(67))) < 5 && std::fabs(centsOff(x, noteHz(64))) < 5, "every note bends by itself");
    setp(kroll, 1); block(64, {press(1, 100)}); a = strokes(); run(1); check(strokes() - a > 8, "Press rolls the note"); block(64, {press(1, 0)});
    // plain bend
    fresh(0); for (int k : {kage, khuman, krmix, ktube}) setp(k, 0);
    setp(kbara, 5); block(64, {bend(0, 8191), E::noteOn(0, 60, 90)}); x = capture(16384); check(std::fabs(centsOff(x, noteHz(62))) < 5, "the bend wheel");

    // the finger
    fresh(0); run(0.1); a = strokes();
    auto touch = [&](double px, double py) { setp(kpadx, float(px)); block(64); setp(kpady, float(py)); run(0.02); };
    check(strokes() == a, "a load is not a touch");
    double mid0 = 0.5 * (screenBar[0].x0 + screenBar[0].x1), mid4 = 0.5 * (screenBar[4].x0 + screenBar[4].x1);
    touch(mid0, 0.2); check(strokes() == a + 1, "a touch strikes"); bool c4 = false; for (auto& b : plugin->engine().bar) c4 = c4 || (b.on && b.note == 60); check(c4, "the first bar is C4");
    touch(mid0 + 0.002, 0.21); check(strokes() == a + 1, "a resting finger does not"); run(0.3);
    touch(mid0 + 0.001, 0.22); check(strokes() == a + 2, "the same bar again is a new tap");
    for (int i = 0; i <= 60; i++) { setp(kpadx, float(mid0 + (mid4 - mid0) * i / 60)); block(256); }
    std::printf("finger: a slide over five bars: %d strokes\n", int(strokes() - a - 2)); check(strokes() == a + 6, "a slide is a glissando");
    plugin->setProgram(0); plugin->reset(); run(0.1); check(strokes() == 0, "picking a program does not strike");
    // the lamps
    fresh(0); block(128, {E::noteOn(0, 60, 110)}); run(1); check(plugin->get(kl00) == 0, "the lamps wait two seconds after a load");
    run(1.5); block(128, {E::noteOn(0, 60, 110)}); run(0.12); std::printf("lamp: C4 at %.2f, D4 at %.2f\n", plugin->get(kl00), plugin->get(kl00 + 1)); check(plugin->get(kl00) > 0.6f && plugin->get(kl00 + 1) == 0, "the struck bar lights");
    run(9); check(plugin->get(kl00) == 0, "and goes dark");
}

static void parts(int share) {
    // every sound parameter changes the sound: each at its two ends in a setting where it can be heard
    std::vector<std::string> dead;
    auto play = [&](int id, float v) {
        fresh(0); rate = 44100; ppq = 0;
        for (auto s : std::initializer_list<std::pair<int, float>>{{kmorph, 50}, {kmotor, 60}, {kbow, 40}, {kbuzz, 60}, {kbpoint, 10}, {kbox, 50}, {krattle, 60}, {kroll, 2}, {krelease, 50},
             {khalo, 50}, {klofi, 70}, {kcmix, 50}, {kemix, 50}, {krmix, 40}, {kstick, 60}, {khuman, 40}, {kage, 50}, {kbswell, 5}, {kbgrit, 60}}) setp(s.first, s.second);
        const bool weave = id >= kweave && id <= kstage;
        if (weave) { setp(kweave, 1); setp(kpartner, 2); if (id == krests) setp(krests, 40); }
        if (id == kbarb) setp(kmorph, 60);
        if (id == kkey) setp(ktuning, 4);
        if (id == kpartner) setp(kwpat, 3);
        setp(id, v);
        std::vector<double> all;
        run(0.1); block(128, {press(0, 80), bend(0, 3000), E::cc(0, 1, 90), E::noteOn(0, 41, 60)}); run(0.03); block(128, {E::noteOn(0, 65, 120), E::noteOn(0, 72, 100)});
        auto a = capture(128 * 260); all.insert(all.end(), a.begin(), a.end());
        block(128, {E::noteOff(0, 41), E::noteOff(0, 65), E::noteOff(0, 72)}); block(128, {E::noteOn(0, 67, 100)});
        auto b = capture(128 * 160); all.insert(all.end(), b.begin(), b.end());
        return all;
    };
    for (int j = 1; j < kSound; j++) {
        if (j % SHARES != share) continue;
        if (j == kbaroct) continue;                   // moves the screen's bars, not the sound
        const auto& d = plugin->param(j);
        float lo = d.min, hi = d.max; std::string name = d.name;
        auto a = play(j, lo), b = play(j, hi);
        double df = 0, s = 0;
        for (size_t i = 0; i < a.size(); i++) { df += (a[i] - b[i]) * (a[i] - b[i]); s += a[i] * a[i] + b[i] * b[i]; }
        if (df < 1e-5 * s) dead.push_back(name);
    }
    for (auto& n : dead) std::printf("dead knob: %s\n", n.c_str());
    check(dead.empty(), "every knob does something");
    std::printf("parts: share %d of the sound knobs: all change the sound\n", share);
}
// build/tour.wav: each bar alone, C3 C4 C5, soft then hard, for looking at
static void tour() {
    tape.clear();
    for (int k = 0; k < NKINDS; k++) { fresh(0); setp(kbara, float(k)); setp(krmix, 0); record = true; for (int n : {48, 60, 72}) for (int v : {50, 120}) { block(128, {E::noteOn(0, n, v)}); run(0.5); } record = false; }
    wav("build/tour.wav");
}
static void speed() {
    auto time = [&](const char* what) { spent = 0; rendered = 0; run(6); std::printf("speed: %s: %.2f %% of one core of this PC\n", what, 100 * spent / (rendered / rate)); };
    fresh(0); run(1);
    block(128, {E::noteOn(0, 48, 100), E::noteOn(0, 55, 100), E::noteOn(0, 60, 100), E::noteOn(0, 64, 100)});
    time("first program, four keys");
    fresh(0); setp(kbara, 5); setp(kweave, 1); setp(kwrate, 5); setp(kwoct, 3); block(128, {E::noteOn(0, 48, 100), E::noteOn(0, 55, 100), E::noteOn(0, 60, 100), E::noteOn(0, 64, 100)});
    time("vibraphone, Weave at 1/32 over three octaves");
    fresh(0);
    for (int k : {kbow, khalo, kbuzz, kbox, krattle, kmotor, kcmix, kemix, klofi, kdrive, ksqueeze, krmix}) setp(k, 60);
    setp(kbara, 5); setp(kctype, 3); setp(ktube, 100); setp(kroll, 2); setp(krrate, 24);
    block(128, {E::cc(0, 64, 127)});
    for (int k = 0; k < 24; k++) block(128, {E::noteOn(0, 36 + 2 * k, 110)});
    time("worst case: 24 bowed, buzzing, rolling bars and every effect");
}
// the parts do not depend on each other, so they can run side by side (speed last, alone)
// The first note after a load against the same note later: does it come in at its full level, or fade in? `soon`: it arrives in the
// very first block, before a silent one could settle anything. Peak of the first 12 ms and level of the first 3 ms, in dB.
template <class F> static void firstNote(const char* name, int note, F setup) {
    for (bool soon : {false, true}) {
        double peak[2] = {}, sum[2] = {};
        fresh(0); setup();
        if (!soon) run(0.5);
        for (int k = 0; k < 2; k++) {
            block(128, {E::noteOn(0, note, 100)});
            for (int b = 0; b < 4; b++) {
                for (int i = 0; i < 128; i++) { peak[k] = std::max(peak[k], double(std::fabs(L[i]))); if (b == 0) sum[k] += double(L[i]) * L[i]; }
                block(128);
            }
            block(128, {E::noteOff(0, note)}); run(4);
        }
        const double p = 20 * std::log10(peak[0] / peak[1]), e = 10 * std::log10((sum[0] + 1e-20) / (sum[1] + 1e-20));
        std::printf("first note, %-22s %s: peak %+5.1f dB, first 3 ms %+5.1f dB against the second\n", name, soon ? "at once    " : "after 0.5 s", p, e);
        if (!std::getenv("MEASURE")) check(std::fabs(p) < 1.5, "the first note does not fade in");
    }
}
static void firstNotes() {
    firstNote("as it comes", 48, [] { setp(krmix, 0); setp(khuman, 0); });
    firstNote("high bar", 84, [] { setp(krmix, 0); setp(khuman, 0); });
    firstNote("Squeeze 100", 48, [] { setp(krmix, 0); setp(khuman, 0); setp(ksqueeze, 100); });
    firstNote("Drive 100", 48, [] { setp(krmix, 0); setp(khuman, 0); setp(kdrive, 100); });
}
int main(int argc, char** argv) {
    bool save = false; std::vector<std::string> want;
    for (int i = 1; i < argc; i++) if (!std::strcmp(argv[i], "--wav")) save = true; else want.push_back(argv[i]);
    auto on = [&](const char* n) { return want.empty() || std::find(want.begin(), want.end(), n) != want.end(); };
    plugin = new Malletz();
    if (on("bars")) { tuning(); ringing(); mallets(); levels(); extras(); firstNotes(); }
    if (on("hands")) hands();
    for (int i = 0; i < SHARES; i++) {
        const std::string n = std::to_string(i);
        if (on("parts") || (!want.empty() && on(("parts" + n).c_str()))) parts(i);
        if (on("bank") || (!want.empty() && on(("bank" + n).c_str()))) bank(save, i);
    }
    if (on("stress")) stress();
    if (!want.empty() && on("tour")) tour();
    if (!want.empty() && on("first")) firstNotes();
    if (on("speed")) speed();
    std::printf("probe: all checks passed\n");
    return 0;
}

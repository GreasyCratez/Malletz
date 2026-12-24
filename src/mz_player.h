// GreasyCratez Malletz: the hands. SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
//   keys, pads, a finger on the screen -> strokes. A held key can be rolled (Roll: Press or Hold), by two hands that share a
//   chord the way four mallets do. Weave: two players share the chord you hold, each with a part; Gaps gives the second
//   player exactly the steps the first leaves out, the way interlocking xylophone music is played.
// Everything becomes a Stroke with a wait in samples, so strokes land on the right sample, not on the block.
#pragma once
#include "mz_bars.h"

namespace mz {

struct Hands {                                    // the settings, once a block
    int roll = 1, style = 0, sync = 0; float rate = 11, swell = 0, loose = 0.3f, level = 0.72f, press = 0.6f;
    float flam = 0, ripple = 0, curve = 0;
    bool weave = false, latch = false; int pat = 0, wrate = 3, oct = 1, partner = 1, voice = 4, shift = 0; float drift = 0;
    float swing = 0, accent = 0.4f, rests = 0, plevel = 1, phard = 0, stage = 0.6f;
};
struct Song { double beat = 0, bpm = 120; bool playing = false; };      // where the song is at the start of this tick

struct Player {
    static constexpr int NHELD = 24, NQ = 128;
    struct Held { bool down = false, pedal = false; int note = 0, ch = 0, count = 0; float vel = 0, phase = 0, every = 1; double age = 0; unsigned stamp = 0; };
    Bars& bars;
    Hands set;
    Held held[NHELD];
    Stroke queue[NQ]; bool used[NQ] = {};
    Rng rng;
    unsigned seq = 0;
    // rolls
    float rollPhase = 0; int stroke = 0; bool rolling = false; long lastGrid = 0;
    // clusters of keys
    float sinceKey = 1e9f; int cluster = 0;
    // weave
    struct Tone { int note, ch; float vel; };
    Tone chord[NHELD]; int nChord = 0;
    double free = 0; long next[2] = {}; bool started = false; int walk[2] = {};

    explicit Player(Bars& b) : bars(b) {}
    void reset()
    {
        for (auto& h : held) h = Held{};
        std::memset(used, 0, sizeof used);
        rng.s = 0x1F123BB5u; seq = 0; rollPhase = 0; stroke = 0; rolling = false; lastGrid = 0; sinceKey = 1e9f; cluster = 0;
        nChord = 0; free = 0; started = false; next[0] = next[1] = 0; walk[0] = walk[1] = 0;
    }

    void ask(const Stroke& s)
    {
        for (int i = 0; i < NQ; ++i) if (!used[i]) { used[i] = true; queue[i] = s; return; }
    }
    void forget(int note, int ch) { for (int i = 0; i < NQ; ++i) if (used[i] && queue[i].up == 0 && queue[i].note == note && queue[i].ch == ch) used[i] = false; }

    float ms(float x) const { return x * 0.001f * bars.ctl.sr; }

    // ---- keys -----------------------------------------------------------------------------------------------------------
    void noteOn(int ch, int note, float v, int wait)
    {
        const float vel = std::pow(clampf(v, 0.004f, 1.0f), std::exp2(set.curve * 1.2f));
        Held* h = nullptr;
        for (auto& k : held) if ((k.down || k.pedal) && k.note == note && k.ch == ch) h = &k;
        for (auto& k : held) if (!h && !k.down && !k.pedal) h = &k;
        if (!h) { h = &held[0]; for (auto& k : held) if (k.stamp < h->stamp) h = &k; }
        bool any = false;
        for (auto& k : held) any = any || k.down;
        *h = Held{}; h->down = true; h->note = note; h->ch = ch; h->vel = vel; h->stamp = ++seq; h->every = 0.8f + 0.4f * rng.uni();
        const bool fresh = sinceKey > ms(45);
        if (fresh) cluster = 0; else ++cluster;
        sinceKey = 0;
        if (set.weave)
        {
            if (set.latch && !any) nChord = 0;    // a new hand on the keys: a new chord
            chordAdd(note, ch, vel);
            return;
        }
        if (fresh && bars.ctl.hdamp > 0.003f) bars.handDamp(note);
        Stroke s; s.note = note; s.ch = ch; s.vel = vel; s.wait = wait + (int)ms(set.ripple * (float)cluster);
        ask(s);
        if (set.flam > 0.5f) { s.wait += (int)ms(set.flam); s.vel = vel * 0.6f; s.side = 1; s.hard = -0.05f; ask(s); }
    }
    void noteOff(int ch, int note, bool pedal)
    {
        for (auto& k : held)
            if (k.down && k.note == note && k.ch == ch) { k.down = false; k.pedal = pedal; if (!pedal && !set.latch) chordDrop(note, ch); }
        bars.keyUp(ch, note, pedal);
        // a very short note whose stroke is still waiting (Ripple, Flam) still sounds; it just counts as let go
        for (int i = 0; i < NQ; ++i) if (used[i] && queue[i].up == 0 && queue[i].note == note && queue[i].ch == ch) queue[i].up = queue[i].wait + (int)ms(60);
    }
    void pedalUp(int ch, bool all)
    {
        for (auto& k : held) if (k.pedal && !k.down && (all || k.ch == ch)) { k.pedal = false; if (!set.latch) chordDrop(k.note, k.ch); }
        bars.pedalUp(ch, all);
    }
    void allOff(int ch, bool all, bool now)
    {
        for (auto& k : held) if (all || k.ch == ch) k.down = k.pedal = false;
        for (int i = 0; i < NQ; ++i) if (all || queue[i].ch == ch) used[i] = false;
        nChord = 0;
        bars.allOff(ch, all, now);
    }
    void rechord()                                // Weave or Latch switched: the keys that are down now are the chord
    {
        nChord = 0;
        if (set.weave) for (const auto& k : held) if (k.down || k.pedal) chordAdd(k.note, k.ch, k.vel);
    }
    void touch(int note, float vel, float place, int wait)          // a finger on the screen's bars
    {
        Stroke s; s.note = note; s.vel = vel; s.place = place; s.wait = wait; s.up = (int)ms(350);
        ask(s);
    }
    void chordAdd(int note, int ch, float vel)
    {
        for (int i = 0; i < nChord; ++i) if (chord[i].note == note) { chord[i].vel = vel; chord[i].ch = ch; return; }
        if (nChord >= NHELD) return;
        int i = nChord++;
        while (i > 0 && chord[i - 1].note > note) { chord[i] = chord[i - 1]; --i; }
        chord[i] = { note, ch, vel };
    }
    void chordDrop(int note, int ch)
    {
        for (int i = 0; i < nChord; ++i) if (chord[i].note == note && chord[i].ch == ch) { for (int j = i; j + 1 < nChord; ++j) chord[j] = chord[j + 1]; --nChord; return; }
    }

    // ---- rolls ----------------------------------------------------------------------------------------------------------
    float pressOf(const Held& k) const { return bars.expr[k.ch & 15].press; }
    bool rolls(const Held& k) const { return (k.down || k.pedal) && (set.roll == 2 || (set.roll == 1 && k.down && pressOf(k) > 0.22f)); }
    float pushed(const Held& k) const { const float p = pressOf(k); return set.roll == 1 ? sat((p - 0.22f) / 0.78f) : p; }

    void again(const Held& k, int hand, float later, float gain)
    {
        const float sr = bars.ctl.sr, tm = (float)(k.age / (2.2 * sr)), a = std::fabs(set.swell) * 0.88f;
        float lv = lerp(0.35f, 1.25f, set.level);
        if (a > 0.003f) lv *= set.swell > 0 ? lerp(1 - a, 1.0f, sat(tm)) : lerp(1.0f, 1 - a, sat(tm));
        lv *= 1.0f + 0.7f * set.press * pushed(k);
        Stroke s; s.note = k.note; s.ch = k.ch; s.side = hand ? 1.0f : -1.0f;
        s.vel = clampf(k.vel * lv * gain * (1.0f + 0.35f * set.loose * rng.bi()), 0.02f, 1.0f);
        s.hard = (hand ? 0.02f : -0.02f) + 0.08f * set.loose * rng.bi();
        s.wait = (int)later;
        s.up = 0;
        ask(s);
    }

    void rollTick(int n, const Song& song)
    {
        const float sr = bars.ctl.sr;
        int list[NHELD], m = 0; float p = 0;
        for (int i = 0; i < NHELD; ++i)
        {
            Held& k = held[i];
            if (!k.down && !k.pedal) continue;
            k.age += n;
            if (set.weave || set.roll == 0 || !rolls(k)) { k.count = 0; k.phase = 0; continue; }
            int j = m++;
            while (j > 0 && held[list[j - 1]].note > k.note) { list[j] = list[j - 1]; --j; }
            list[j] = i;
            p = std::max(p, pushed(k));
        }
        if (m == 0) { rolling = false; return; }
        static const float beats[] = { 0, 1, 0.5f, 1.0f / 3, 0.25f, 1.0f / 6, 0.125f, 1.0f / 12 };
        const float each = beats[set.sync];
        const float hz = set.sync ? (float)song.bpm / (60.0f * each) : std::min(40.0f, set.rate * std::exp2(1.5f * set.press * p));
        const float step = sr / hz, jitter = set.sync ? 0.10f : 0.30f;
        if (!rolling) { rolling = true; stroke = 1; rollPhase = set.roll == 1 ? 0.8f : 0.0f; lastGrid = each > 0 ? (long)std::floor(song.beat / each) : 0; }
        auto late = [&] { return set.loose * jitter * step * rng.uni(); };
        if (set.style == 3)                       // Rain: every key by itself
        {
            for (int j = 0; j < m; ++j)
            {
                Held& k = held[list[j]];
                k.phase += (float)n / step * 0.6f;
                if (k.phase >= k.every) { k.phase = 0; k.every = 0.45f + 1.1f * rng.uni(); again(k, (int)(k.count++ & 1), 0, 0.7f + 0.4f * rng.uni()); }
            }
            return;
        }
        if (set.style == 4)                       // Bounce: a dropped mallet
        {
            for (int j = 0; j < m; ++j)
            {
                Held& k = held[list[j]];
                const float gap = 2.4f * step * std::pow(0.80f, (float)k.count);
                if (gap < 0.014f * sr) continue;
                k.phase += (float)n;
                if (k.phase >= gap) { k.phase -= gap; ++k.count; again(k, 0, 0, std::pow(0.86f, (float)k.count)); }
            }
            return;
        }
        bool hit = false; float at = 0;
        if (set.sync && song.playing)
        {
            const double b = song.beat + (double)n * song.bpm / (60.0 * sr);
            const long g = (long)std::floor(b / each + 1e-7);
            if (g != lastGrid) { hit = true; lastGrid = g; at = (float)std::max(0.0, (double)n - (b - (double)g * each) * 60.0 * sr / song.bpm); }
        }
        else
        {
            rollPhase += (float)n / step;
            if (rollPhase >= 1) { rollPhase = std::min(rollPhase - 1, 0.99f); hit = true; at = std::max(0.0f, (float)n - rollPhase * step); }
        }
        if (!hit) return;
        const int hand = stroke & 1;
        if (set.style == 2) for (int j = 0; j < m; ++j) again(held[list[j]], hand, at + late(), 1);
        else if (set.style == 1 || m == 1) again(held[list[stroke % m]], hand, at + late(), 1);
        else { const int half = (m + 1) / 2; for (int j = hand ? half : 0; j < (hand ? m : half); ++j) again(held[list[j]], hand, at + late(), 1); }      // lower notes left, upper right
        ++stroke;
    }

    // ---- two players ----------------------------------------------------------------------------------------------------
    int part(int pat, long s, int N, int who)     // which note of the ladder on step s, or -1
    {
        static const signed char skip[8] = { 0, -1, 2, 1, -1, 3, -1, 2 }, gyil[12] = { 0, -1, 2, -1, 1, 3, -1, 2, -1, 1, -1, 3 };
        static const signed char kingdom[12] = { 0, -1, 1, -1, 2, -1, 1, -1, 3, -1, 2, -1 }, eighteen[12] = { 0, 1, -1, 2, 1, -1, 3, -1, 2, 1, -1, 2 };
        static const signed char tumbao[16] = { 0, -1, -1, 2, -1, -1, 1, -1, -1, -1, 3, -1, 2, -1, -1, -1 }, cradle[12] = { 0, -1, 2, 3, -1, 2, 1, -1, 2, 3, -1, 2 };
        static const signed char clap[12] = { 0, 1, -1, 2, 0, 1, -1, 3, -1, 2, 1, -1 };
        const long L = std::max(1, N);
        auto md = [](long a, long b) { return (int)(((a % b) + b) % b); };
        switch (pat)
        {
            case 0: return md(s, L);
            case 1: return (int)L - 1 - md(s, L);
            case 2: { const long c = std::max(1L, 2 * L - 2); const int i = md(s, c); return i < L ? i : (int)(c - i); }
            case 3: return skip[md(s, 8)];
            case 4: return gyil[md(s, 12)];
            case 5: return kingdom[md(s, 12)];
            case 6: return eighteen[md(s, 12)];
            case 7: return tumbao[md(s, 16)];
            case 8: return cradle[md(s, 12)];
            case 9: return clap[md(s, 12)];
            case 10: { const int i = md(s, 2 * L); return (i & 1) ? (i / 2 + 2) : i / 2; }
            default: { int& w = walk[who]; w += rng.uni() < 0.5f ? 1 : -1; if (rng.uni() < 0.2f) w += 2; w = md(w, L); return w; }
        }
    }
    static bool dense(int pat) { return pat <= 2 || pat >= 10; }

    void step(int who, long s, float wait, float stepLen)
    {
        const int N = nChord * set.oct;
        int i;
        if (who == 0)
        {
            i = part(set.pat, s, N, 0);
            if (set.partner == 1 && dense(set.pat) && (s & 1)) i = -1;                    // one line shared out: even steps here ...
        }
        else if (set.partner == 1)
        {
            if (dense(set.pat)) i = (s & 1) ? part(set.pat, s, N, 1) : -1;                // ... odd steps there
            else i = part(set.pat, s, N, 1) >= 0 ? -1 : (int)(((s * 3 + 2) % 5 + 5) % 5);
        }
        else
        {
            i = part(set.pat, s, N, 1);
            if (set.partner == 3 && i >= 0) i = std::max(0, std::max(N, 4) - 1 - i);
        }
        if (i < 0 || (set.rests > 0.003f && rng.uni() < set.rests * 0.85f)) return;
        if (who && set.voice == 2) ++i;
        i %= N;
        const Tone& t = chord[i % nChord];
        Stroke k;
        k.note = t.note + 12 * (i / nChord) + (who ? (set.voice == 0 ? -12 : set.voice == 3 ? 7 : set.voice == 4 ? 12 : 0) : 0);
        while (k.note > 115) k.note -= 12;
        k.ch = t.ch;
        const bool strong = (s & 3) == 0;
        k.vel = clampf(t.vel * (strong ? 1.0f + 0.15f * set.accent : 1.0f - 0.55f * set.accent) * (1.0f + 0.10f * rng.bi()), 0.03f, 1.0f);
        k.hard = who ? 0.45f * set.phard : 0.0f;
        k.pan = (who ? 0.75f : -0.75f) * set.stage;
        k.gain = who ? set.plevel : 1.0f;
        k.wait = (int)(wait + ((s & 1) ? set.swing * 0.5f * stepLen : 0.0f));
        k.up = std::max(1, k.wait + (int)(0.9f * stepLen));
        ask(k);
    }
    void weaveTick(int n, const Song& song)
    {
        if (!set.weave || nChord == 0) { started = false; free = 0; return; }
        static const double beats[] = { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 };
        const double each = beats[set.wrate], sr = bars.ctl.sr, stepLen = each * 60.0 * sr / song.bpm;
        const double a0 = song.playing ? song.beat / each : free, len = (double)n / stepLen;
        if (!song.playing) free += len; else free = a0 + len;
        const int people = set.partner ? 2 : 1;
        for (int w = 0; w < people; ++w)
        {
            const double rate = w ? 1.0 + set.drift * 0.01 : 1.0, a = a0 * rate + (w ? set.shift : 0), b = a + len * rate;
            if (!started || std::fabs(a - (double)next[w]) > 1.5) next[w] = (long)std::ceil(a - 1e-6);
            for (int guard = 0; (double)next[w] < b && guard < 4; ++guard) { step(w, next[w], (float)std::max(0.0, ((double)next[w] - a) / (b - a) * n), (float)(stepLen / rate)); ++next[w]; }
        }
        if (people == 1) next[1] = next[0] + set.shift;
        started = true;
    }

    void tick(int n, const Song& song)            // n samples, n <= TICK, just before the bars are worked out
    {
        sinceKey += (float)n;
        rollTick(n, song);
        weaveTick(n, song);
        for (int i = 0; i < NQ; ++i)
        {
            if (!used[i]) continue;
            Stroke& s = queue[i];
            if (s.wait >= n) { s.wait -= n; if (s.up > n) s.up -= n; continue; }
            s.wait = std::max(0, s.wait);
            bars.strike(s);
            used[i] = false;
        }
    }
};

}  // namespace mz

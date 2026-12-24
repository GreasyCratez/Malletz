// GreasyCratez Malletz: everything after the bars (from our own Tinez, without its amps, wah, phaser, tremolo and rotor). SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
//   valve -> tone -> squeeze -> chorus
//   -> echo -> lo-fi (tape, record, old sampler) -> room -> width -> volume
// Everything works on up to TICK samples at a time; a part whose knob is at zero costs nothing.
#pragma once
#include "mz_dsp.h"

namespace mz {

// Drive keeps a chord at one loudness: decibels measured by tests/chord_imd.py at 0, 12, 25, 50, 75 and 100.
inline float driveLevel(float d)
{
    static const float at[] = {0, 0.12f, 0.25f, 0.5f, 0.75f, 1.0f}, db[] = {0.0f, 0.8f, -1.4f, -3.7f, 2.0f, 11.1f};
    int i = 0;
    while (i < 4 && d > at[i + 1]) ++i;
    return db[i] + (db[i + 1] - db[i]) * (d - at[i]) / (at[i + 1] - at[i]);
}

struct FxSet {
    float sr = 44100.0f;
    float drive = 0.0f, bassDb = 0, trebleDb = 0;
    float squeeze = 0.15f;
    int cType = 0; float cHz = 0.5f, cDepth = 0.55f, cMix = 0;
    float lofi = 0, lcut = 90, hcut = 5200, mono = 0.6f, wow = 0.45f, flutter = 0.3f, tape = 0.4f, drops = 0.2f;
    float dust = 0.35f, hiss = 0.25f, hum = 0.08f, warp = 0.2f, bits = 0.25f, rate = 0.25f, alias = 0.3f, pump = 0;
    float eMix = 0, eSamples = 16000, eFb = 0.35f, eTone = 0.45f; bool eTape = false;
    float rMix = 0.12f, rSize = 0.45f, rDamp = 0.45f, air = 0.3f;
    float width = 1, volume = 0.5f;
};

struct Fx {
    Rng rng;
    // amp
    Valve valve[2];
    float bassZ[2] = {}, trebZ[2] = {};
    float env = 0, comp = 1;
    // chorus
    static constexpr int CL = 4096;
    float ch[2][CL] = {}, cHp[2] = {}, cLp[2] = {}; int cw = 0; float cPhase = 0, cPhase2 = 0, tap[6] = {}; int cSeen = -1;
    // echo
    static constexpr int EL = 131072;
    std::vector<float> eb[2]; int ew = 0; float eTime = 0, eLp[2] = {}, eHp[2] = {}, ePhase = 0;
    // lo-fi
    float lb[2][CL] = {}; int lw = 0; float wowP = 0, wowP2 = 0, flP = 0, warpP = 0, drift = 0, lDel = 40, holdAcc = 1, held[2] = {}, aa[2] = {};
    Biquad lHp[2], lLp[2], dustBp[2]; float lSeen[3] = { -1, -1, -1 }, drop = 0, dropTo = 0, dropLp[2] = {}, humP = 0, hissZ[2] = {}, play = 0, pumpE = 0, lOn = 0;
    int dropClock = 0;
    Reverb room; float airZ[2] = {};
    float vol = 0, level = 0;
    long idle = 1 << 30;

    void reset(float sr)
    {
        for (auto& v : valve) v.clear();
        for (int i = 0; i < 2; ++i)
        {
            bassZ[i] = trebZ[i] = cHp[i] = cLp[i] = eLp[i] = eHp[i] = 0;
            held[i] = aa[i] = dropLp[i] = hissZ[i] = airZ[i] = 0;
            for (Biquad* b : { &lHp[i], &lLp[i], &dustBp[i] }) b->clear();
            if (eb[i].empty()) eb[i].assign(EL, 0.0f); else std::fill(eb[i].begin(), eb[i].end(), 0.0f);
        }
        std::memset(ch, 0, sizeof ch); std::memset(lb, 0, sizeof lb);
        env = drop = dropTo = play = pumpE = lOn = vol = level = 0; comp = 1;
        lSeen[0] = lSeen[1] = lSeen[2] = -1; cSeen = -1; eTime = 0;
        room.setup(sr);
        dustBp[0].peak(2600, 0.8f, 9, sr); dustBp[1].peak(3400, 0.8f, 9, sr);
        idle = 1 << 30;
    }

    void amp(const FxSet& c, float* x[2], int n)
    {
        const float sr = c.sr;
        const float d = c.drive;
        if (d > 0.004f)
        {
            // little drive leaves a chord alone (it sees less of the signal); a lot squashes it
            const float head = 0.022f + 0.978f * d * d * d, pre = (1 + d * d * 18) * head, post = dB(driveLevel(d)) / ((1 + d * 2.2f + d * d * 2.4f) * head), bias = 0.18f;
            for (int m = 0; m < 2; ++m) for (int i = 0; i < n; ++i) x[m][i] = valve[m].run(x[m][i], pre, post, bias);
        }
        const float bg = dB(c.bassDb) - 1, tr = dB(c.trebleDb) - 1, kb = onePole(260, sr), kt = onePole(2300, sr);
        for (int m = 0; m < 2; ++m)
            for (int i = 0; i < n; ++i)
            {
                float v = x[m][i];
                bassZ[m] += kb * (v - bassZ[m]); trebZ[m] += kt * (v - trebZ[m]);
                v += bg * bassZ[m] + tr * (v - trebZ[m]);
                x[m][i] = v;
            }
        if (c.squeeze > 0.003f)
        {
            const float thr = dB(-12.0f - 18.0f * c.squeeze), ratio = 0.25f + 0.55f * c.squeeze, ka = timeCoef(0.006f, sr), kr = timeCoef(0.16f, sr);
            const float make = std::pow(0.32f / thr, ratio * 0.62f);
            for (int i = 0; i < n; ++i)
            {
                const float p = std::max(std::fabs(x[0][i]), std::fabs(x[1][i]));
                env += (p > env ? ka : kr) * (p - env);
            }
            const float to = (env > thr ? std::pow(thr / env, ratio) : 1.0f) * lerp(1.0f, make, sat(c.squeeze * 4)), st = (to - comp) / (float)n;
            for (int i = 0; i < n; ++i) { comp += st; x[0][i] *= comp; x[1][i] *= comp; }
        }
        else comp = 1;
    }

    // Each type is a set of taps: which line it reads, base delay and swing in ms, where its oscillator is, its place
    void chorus(const FxSet& c, float* x[2], int n)
    {
        struct Tap { int line; float base, swing, phase; int osc; float l, r; };
        struct Type { int n; float dry, wet, low; Tap t[6]; };
        static const Type types[5] = {
            // Quad: one slow triangle, upside down on the second line, each side hearing the other's line backwards. Wide, still.
            { 2, 1.0f, 0.95f, 190, { { 0, 8.2f, 3.4f, 0, 0, 1, -0.55f }, { 1, 8.2f, 3.4f, 0.5f, 0, -0.55f, 1 } } },
            // Ensemble: one line, wet right against dry left: the classic wobble
            { 2, 0.95f, 0.95f, 60, { { 0, 4.4f, 2.6f, 0, 0, 1, 0.1f }, { 1, 5.1f, 2.6f, 0.25f, 0, 0.1f, 1 } } },
            // Tri: three lines a third of a turn apart, left, middle and right
            { 3, 0.85f, 0.85f, 90, { { 0, 9.0f, 3.2f, 0, 0, 1, 0.12f }, { 1, 11.0f, 3.2f, 0.333f, 0, 0.62f, 0.62f }, { 0, 13.0f, 3.2f, 0.667f, 0, 0.12f, 1 } } },
            // Swarm: six taps on two oscillators, a slow and a quick one: the big one
            { 6, 0.70f, 0.62f, 110, { { 0, 7.0f, 3.6f, 0, 0, 1, 0 }, { 1, 9.5f, 3.6f, 0.333f, 0, 0, 1 }, { 0, 12.5f, 3.6f, 0.667f, 0, 0.7f, 0.7f },
                                      { 1, 15.0f, 0.55f, 0, 1, 0.9f, -0.3f }, { 0, 18.0f, 0.55f, 0.333f, 1, -0.3f, 0.9f }, { 1, 21.0f, 0.55f, 0.667f, 1, 0.5f, 0.5f } } },
            // Vibrato: no dry, the pitch itself
            { 2, 0.0f, 1.0f, 0, { { 0, 5.5f, 2.4f, 0, 0, 1, 0 }, { 1, 5.5f, 2.4f, 0.12f, 0, 0, 1 } } },
        };
        if (c.cMix < 0.003f && cSeen < 0) return;
        const float sr = c.sr, ms = 0.001f * sr;
        const Type& k = types[c.cType];
        if (cSeen < 0) { std::memset(ch, 0, sizeof ch); }
        cPhase += c.cHz * (float)n / sr; cPhase -= std::floor(cPhase);
        cPhase2 += (c.cHz * 6.3f + 2.5f) * (float)n / sr; cPhase2 -= std::floor(cPhase2);
        const float quick = 1.0f / (1.0f + 0.35f * c.cHz);       // fast rates swing less, so the pitch does not go sour
        float to[6], st[6];
        for (int j = 0; j < k.n; ++j)
        {
            const Tap& t = k.t[j];
            float o = sinT((t.osc ? cPhase2 : cPhase) + t.phase);
            to[j] = std::max(1.5f, (t.base + t.swing * c.cDepth * 1.25f * quick * o) * ms);
            if (cSeen != c.cType) tap[j] = to[j];
            st[j] = (to[j] - tap[j]) / (float)n;
        }
        cSeen = c.cMix < 0.003f ? -1 : c.cType;
        const float hp = k.low > 0 ? onePole(k.low, sr) : 0, lp = onePole(7800, sr);
        const float mx = c.cMix, dry = lerp(1.0f, k.dry, mx), wet = k.wet * std::sqrt(mx) * (k.dry > 0 ? 0.92f : 1.0f);
        const float dv = c.cType == 4 ? 1 - mx : dry, wv = c.cType == 4 ? mx : wet;
        for (int i = 0; i < n; ++i)
        {
            cw = (cw + 1) & (CL - 1);
            ch[0][cw] = x[0][i]; ch[1][cw] = x[1][i];
            float w[2] = { 0, 0 };
            for (int j = 0; j < k.n; ++j)
            {
                tap[j] += st[j];
                const float v = hermite(ch[k.t[j].line], CL - 1, cw, tap[j]);
                w[0] += k.t[j].l * v; w[1] += k.t[j].r * v;
            }
            for (int m = 0; m < 2; ++m)
            {
                cLp[m] += lp * (w[m] - cLp[m]);
                cHp[m] += hp * (cLp[m] - cHp[m]);
                x[m][i] = dv * x[m][i] + wv * (cLp[m] - cHp[m]);
            }
        }
    }

    void echo(const FxSet& c, float* x[2], int n)
    {
        const float sr = c.sr, want = clampf(c.eSamples, 64, (float)EL - 200);
        if (eTime < 1) eTime = want;
        ePhase += 0.7f * (float)n / sr; ePhase -= std::floor(ePhase);
        const float wob = c.eTape ? 0.0011f * sr * sinT(ePhase) + 0.00012f * sr * sinT(ePhase * 7) : 0.0f;
        const float glide = timeCoef(0.12f, sr), lp = onePole(900.0f * std::exp2(3.6f * c.eTone), sr), hp = onePole(140, sr);
        const float fb = c.eFb, wet = c.eMix * c.eMix * 1.1f, send = c.eMix > 0.003f ? 1.0f : 0.0f;
        for (int i = 0; i < n; ++i)
        {
            eTime += glide * (want - eTime);
            ew = (ew + 1) & (EL - 1);
            float d[2];
            for (int m = 0; m < 2; ++m)
            {
                const float v = hermite(eb[m].data(), EL - 1, ew, eTime + 2 + (m ? wob : -wob) + 0.0011f * sr + 1);
                eLp[m] += lp * (v - eLp[m]); eHp[m] += hp * (eLp[m] - eHp[m]);
                d[m] = eLp[m] - eHp[m];
            }
            const float in = 0.5f * (x[0][i] + x[1][i]) * send;
            eb[0][(size_t)ew] = shape((in + fb * d[1]) * 0.8f) * 1.25f;               // side to side
            eb[1][(size_t)ew] = shape(fb * d[0] * 0.8f) * 1.25f;
            x[0][i] += wet * d[0]; x[1][i] += wet * d[1];
        }
    }

    void lofi(const FxSet& c, float* x[2], int n, bool playing)
    {
        const float A = c.lofi, sr = c.sr;
        if (A < 0.003f) { if (lOn > 0) { lOn = 0; lDel = 40; } return; }
        if (lOn == 0) { std::memset(lb, 0, sizeof lb); lOn = 1; for (int m = 0; m < 2; ++m) { lHp[m].clear(); lLp[m].clear(); } }
        const float dt = (float)n / sr;
        // the amount deepens everything at once; it is never a mix, because dry against warbled is a chorus
        const float lc = 20.0f * std::pow(c.lcut / 20.0f, sat(A * 1.6f)), hc = 18000.0f * std::pow(c.hcut / 18000.0f, std::pow(A, 0.6f));
        if (std::fabs(lc - lSeen[0]) > 0.01f * lc || std::fabs(hc - lSeen[1]) > 0.01f * hc)
        {
            lSeen[0] = lc; lSeen[1] = hc;
            for (int m = 0; m < 2; ++m) { lHp[m].highpass(lc, 0.75f, sr); lLp[m].lowpass(hc, 0.85f, sr); }
        }
        // the motor
        wowP += 0.62f * dt; wowP -= std::floor(wowP); wowP2 += 0.23f * dt; wowP2 -= std::floor(wowP2);
        flP += 8.7f * dt; flP -= std::floor(flP); warpP += 0.5556f * dt; warpP -= std::floor(warpP);
        drift += (rng.bi() - drift) * std::min(1.0f, dt * 5);
        const float wp = sinT(warpP), del = 0.001f * sr * A * (c.wow * c.wow * (3.4f * sinT(wowP) + 2.6f * sinT(wowP2)) + c.flutter * c.flutter * (0.16f * sinT(flP) + 3.0f * drift)
                                                  + c.warp * c.warp * 5.0f * wp * wp * wp);
        const float to = std::max(4.0f, 0.001f * sr * 15.5f * std::max(0.2f, A) + del), sd = (to - lDel) * std::min(1.0f, 0.002f * (float)n * 44100.0f / sr) / (float)n;
        // dropouts: now and then the tape lifts off the head for a moment
        if ((dropClock -= n) <= 0) { const bool hit = rng.uni() < 0.30f * c.drops * A; dropTo = hit ? (0.35f + 0.6f * rng.uni()) * std::min(1.0f, 0.4f + c.drops) : 0.0f; dropClock = (int)(sr * (hit ? 0.03f + 0.12f * rng.uni() : 0.10f)); }
        drop += (dropTo - drop) * std::min(1.0f, dt / 0.012f);
        const float tp = c.tape * A, pre = 1 + 5 * tp * tp + tp, post = 1 / (1 + tp * 0.8f + 1.6f * tp * tp);
        const float step = std::exp2(-(16.0f - 12.0f * std::sqrt(c.bits * A))), inv = 1 / step;
        const float srate = c.rate * A > 0.004f ? sr * std::exp2(-4.2f * std::sqrt(c.rate) * A * 0.95f) / sr : 1.0f;          // of the real rate
        const float aaK = srate < 1 ? 1 - std::exp(-2 * kPi * std::min(0.45f, srate * lerp(0.35f, 1.6f, c.alias))) : 1.0f;
        const float nar = c.mono * sat(A * 1.5f);
        // the noise belongs to the record: it is there while you play and fades two seconds after
        play += ((playing ? 1.0f : 0.0f) - play) * std::min(1.0f, dt / (playing ? 0.05f : 0.9f));
        if (!playing && play < 1e-4f) play = 0;
        const float hs = c.hiss * c.hiss * A * 0.022f * play, hu = c.hum * c.hum * A * 0.05f * play;
        const float dustP = c.dust * c.dust * A * 28.0f / sr, dustG = (0.10f + 0.35f * c.dust) * A * play;
        humP += 60.0f * dt; humP -= std::floor(humP);
        float peak = 0;
        for (int i = 0; i < n; ++i)
        {
            lDel += sd;
            lw = (lw + 1) & (CL - 1);
            const float h = hu > 0 ? hu * (sinT(humP + 60.0f * (float)i / sr) + 0.5f * sinT(3 * (humP + 60.0f * (float)i / sr))) : 0.0f;
            float v[2];
            for (int m = 0; m < 2; ++m)
            {
                lb[m][lw] = x[m][i];
                float y = hermite(lb[m], CL - 1, lw, lDel);
                if (tp > 0.003f) y = shape(y * pre) * post;
                dropLp[m] += 0.06f * (y - dropLp[m]);
                y += drop * (0.55f * dropLp[m] - y);
                aa[m] += aaK * (y - aa[m]);
                v[m] = aa[m];
            }
            holdAcc += srate;
            if (holdAcc >= 1)
            {
                holdAcc -= 1; if (holdAcc >= 1) holdAcc = 0;
                for (int m = 0; m < 2; ++m) held[m] = step > 2e-5f ? step * std::floor(v[m] * inv + 0.5f) : v[m];
            }
            for (int m = 0; m < 2; ++m)
            {
                float d = 0;
                if (rng.uni() < dustP) { const float r = rng.uni(); d = dustG * (r * r * r + 0.06f) * (rng.uni() < 0.5f ? -1.0f : 1.0f); }
                const float w = rng.bi() * hs;
                hissZ[m] = 0.4f * hissZ[m] + w;
                v[m] = lLp[m].run(lHp[m].run(held[m] + dustBp[m].run(d))) + hissZ[m] + h;
            }
            const float md = 0.5f * (v[0] + v[1]), s = 0.5f * (v[0] - v[1]) * (1 - nar);
            x[0][i] = md + s; x[1][i] = md - s;
            peak = std::max(peak, std::fabs(md));
        }
        if (c.pump > 0.003f)                                     // a slow limiter: ducks on the hit, breathes back
        {
            const float was = pumpE;
            pumpE += (peak - pumpE) * std::min(1.0f, dt / (peak > pumpE ? 0.004f : 0.28f));
            const float p = c.pump * A * 9.0f, g0 = 1 / (1 + p * was), g1 = 1 / (1 + p * pumpE), up = 1 + 1.3f * c.pump * A;
            for (int i = 0; i < n; ++i) { const float g = up * (g0 + (g1 - g0) * (float)(i + 1) / (float)n); x[0][i] *= g; x[1][i] *= g; }
        }
    }

    void process(const FxSet& c, float* L, float* R, int n, bool playing)
    {
        float* x[2] = { L, R };
        const float sr = c.sr;
        float in = 0;
        for (int i = 0; i < n; ++i) in = std::max(in, std::max(std::fabs(L[i]), std::fabs(R[i])));
        if (idle > (long)(6 * sr)) vol = c.volume;               // still asleep: the note that wakes it starts at its full level
        if (playing || in > 1e-6f || level > 2e-6f) idle = 0; else idle += n;
        if (idle > (long)(6 * sr))                               // asleep
        {
            std::memset(L, 0, sizeof(float) * (size_t)n); std::memset(R, 0, sizeof(float) * (size_t)n);
            level = 0;
            return;
        }
        amp(c, x, n); chorus(c, x, n); echo(c, x, n);
        lofi(c, x, n, playing);
        room.decay(0.35f + c.rSize * c.rSize * 5.0f);
        const float damp = onePole(10500.0f * std::pow(0.16f, c.rDamp), sr), wet = c.rMix * c.rMix * 1.5f, air = c.air, ak = onePole(2800, sr), gK = timeCoef(0.012f, sr);
        const int late = std::min(Reverb::PRE - 2, (int)(air * air * 0.060f * sr));
        float peak = 0;
        auto guard = [](float v) { const float a = std::fabs(v); if (a <= 0.75f) return v; const float o = 0.75f + 0.25f * shape((a - 0.75f) * 4.0f); return v < 0 ? -o : o; };
        for (int i = 0; i < n; ++i)
        {
            float a, b;
            room.run((L[i] + R[i]) * 0.5f, late, damp, a, b);
            airZ[0] += ak * (a - airZ[0]); airZ[1] += ak * (b - airZ[1]);
            a += 1.4f * air * (a - airZ[0]); b += 1.4f * air * (b - airZ[1]);
            const float l = L[i] + wet * a, r = R[i] + wet * b, md = 0.5f * (l + r), sd = 0.5f * (l - r) * c.width;
            vol += gK * (c.volume - vol);
            L[i] = guard((md + sd) * vol); R[i] = guard((md - sd) * vol);
            peak = std::max(peak, std::max(std::fabs(L[i]), std::fabs(R[i])));
        }
        level += (peak - level) * (peak > level ? 1.0f : std::min(1.0f, (float)n / (0.3f * sr)));
    }
};

}  // namespace mz

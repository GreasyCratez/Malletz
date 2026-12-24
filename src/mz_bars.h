// GreasyCratez Malletz: the bars. SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
// Our own design from published acoustics (free bars 1 : 2.76 : 5.40 : 8.93; marimba and vibraphone bars cut to 1 : 4 : 10,
// xylophone bars to 1 : 3 : 6; closed tubes a quarter wave long). No code or tables from any other instrument.
//
// A BAR is eight vibrations (two vectors of four). A MALLET is a push that lasts from 0.15 to 6 ms: its length alone decides
// how bright the bar answers, and noise in the push is the stick. The push goes into whatever the bar is still doing, so a
// second stroke on a ringing bar adds to it and the head damps it a little, as it does on wood. That is why rolls roll.
//   where it lands   weighs every vibration by its shape there (centre: odd ones; over the cord: no fundamental; the end: all)
//   the tube         one more resonator, driven by the bar's fundamental: it speaks a moment later and shortens the bar;
//                    out of tune it is quieter and the bar rings longer
//   the membrane     what the tube's swing pushes past a threshold rattles through a band-pass: soft notes stay clean
//   the motor        opens and closes the tubes: it moves the fundamental and the tube, not the overtones
//   the bow          keeps chosen vibrations at a level for as long as the key is down
#pragma once
#include "mz_dsp.h"

namespace mz {

constexpr int NB = 24, NM = 8, NKINDS = 15;

struct Kind {
    float ratio[NM], amp[NM], t60[NM];            // 0..4 bend the bar, 5 and 6 twist it, 7 is the highest
    float slope;                                  // keys for the ring to halve
    float tube, soft, thump;                      // how much a tube helps it; contact length; thump of the frame
};

// The same place in every row means the same kind of movement, so a Morph between two rows always makes sense.
static const Kind kinds[NKINDS] = {
    // Marimba
    { { 1, 3.94f, 9.35f, 16.4f, 24.8f, 2.44f, 6.35f, 33 }, { 1, .36f, .17f, .08f, .04f, .025f, .04f, .02f }, { 1.75f, .52f, .21f, .12f, .07f, .20f, .10f, .05f }, 17, 1.0f, 1.15f, .8f },
    // Xylophone
    { { 1, 3.00f, 6.15f, 10.7f, 16.1f, 2.12f, 4.75f, 22 }, { 1, .75f, .52f, .30f, .18f, .06f, .09f, .10f }, { .80f, .42f, .23f, .13f, .09f, .20f, .12f, .05f }, 20, .7f, .75f, .6f },
    // Balafon
    { { 1, 2.88f, 5.62f, 9.6f, 14.1f, 1.92f, 4.42f, 19 }, { 1, .55f, .36f, .22f, .13f, .11f, .10f, .07f }, { .72f, .26f, .13f, .08f, .05f, .16f, .08f, .04f }, 19, 1.0f, 1.0f, 1.0f },
    // Log Drum
    { { 1, 1.53f, 2.87f, 4.35f, 6.10f, 2.10f, 3.55f, 9.2f }, { 1, .55f, .30f, .20f, .12f, .20f, .10f, .06f }, { .46f, .30f, .17f, .11f, .07f, .20f, .10f, .05f }, 24, .8f, 1.3f, 1.6f },
    // Bamboo
    { { 1, 2.01f, 3.12f, 4.85f, 7.40f, 1.50f, 4.05f, 11.2f }, { 1, .60f, .28f, .22f, .15f, .10f, .16f, .10f }, { .36f, .30f, .14f, .09f, .06f, .15f, .10f, .04f }, 26, 1.0f, .9f, .5f },
    // Vibraphone
    { { 1, 4.00f, 10.05f, 17.7f, 27.2f, 2.62f, 6.65f, 39 }, { 1, .27f, .13f, .06f, .03f, .012f, .02f, .012f }, { 8.0f, 3.0f, 1.15f, .55f, .32f, .50f, .38f, .18f }, 26, 1.0f, 1.0f, .25f },
    // Glockenspiel
    { { 1, 2.756f, 5.404f, 8.933f, 13.34f, 3.60f, 7.20f, 18.6f }, { 1, .48f, .36f, .22f, .13f, .05f, .05f, .07f }, { 5.2f, 3.1f, 1.7f, .95f, .55f, .80f, .50f, .30f }, 30, .4f, .6f, .1f },
    // Celeste
    { { 1, 4.02f, 9.80f, 16.9f, 25.2f, 2.30f, 6.10f, 34 }, { 1, .15f, .07f, .03f, .015f, .02f, .015f, .01f }, { 3.4f, .85f, .26f, .14f, .08f, .30f, .15f, .06f }, 28, .9f, 1.35f, .5f },
    // Kalimba
    { { 1, 5.65f, 14.7f, 8.90f, 21.5f, 2.005f, 3.02f, 28 }, { 1, .20f, .10f, .05f, .05f, .10f, .03f, .04f }, { 2.3f, .34f, .12f, .20f, .08f, 1.05f, .50f, .05f }, 24, .5f, .55f, .9f },
    // Music Box
    { { 1, 6.27f, 17.5f, 10.6f, 26.5f, 2.01f, 3.98f, 34 }, { 1, .34f, .16f, .06f, .06f, .09f, .06f, .05f }, { 3.6f, 1.25f, .45f, .60f, .20f, 1.8f, .90f, .12f }, 30, .3f, .4f, .2f },
    // Steel Pan
    { { 1, 2.003f, 3.01f, 4.03f, 5.12f, 2.94f, 6.07f, 8.15f }, { 1, .80f, .30f, .32f, .13f, .15f, .10f, .07f }, { 1.5f, 1.25f, .70f, .65f, .40f, .35f, .30f, .22f }, 34, .3f, 1.1f, .3f },
    // Gong Chime
    { { 1, 1.52f, 2.76f, 3.46f, 3.93f, 1.0052f, 5.40f, 8.90f }, { 1, .42f, .28f, .26f, .18f, .55f, .14f, .09f }, { 4.4f, 2.6f, 1.5f, 1.3f, 1.0f, 4.2f, .60f, .35f }, 36, .5f, .95f, .4f },
    // Tubular Bell
    { { 1, 2.00f, 2.99f, 4.14f, 5.43f, .502f, 6.79f, 8.21f }, { .42f, 1.0f, .85f, .60f, .42f, .10f, .28f, .18f }, { 9.0f, 7.5f, 6.0f, 4.4f, 3.1f, 6.0f, 2.1f, 1.4f }, 48, .1f, .55f, .2f },
    // Glass
    { { 1, 2.32f, 4.25f, 6.63f, 9.38f, 1.003f, 3.10f, 12.6f }, { 1, .34f, .22f, .14f, .09f, .22f, .06f, .05f }, { 3.6f, 1.7f, .90f, .50f, .30f, 3.0f, .60f, .20f }, 28, .5f, .7f, .05f },
    // Stone
    { { 1, 2.73f, 5.22f, 8.45f, 12.4f, 1.85f, 4.30f, 17 }, { 1, .60f, .44f, .28f, .16f, .09f, .10f, .08f }, { .95f, .52f, .30f, .18f, .11f, .25f, .15f, .07f }, 24, .6f, .6f, .5f },
};

struct Expr { float bend = 0, press = 0, slide = 0; };      // of one MIDI channel: semitones, 0..1, -1..1

struct Ctl {
    float sr = 44100.0f;
    int kindA = 0, kindB = 5;
    float morph = 0, hard = 0.42f, strike = 0.24f, ring = 0, motor = 0;
    float over = 0, oring = 0, warp = 0, dead = 0, weight = 0.4f, stick = 0.3f, touch = 0.55f, mlevel = 1;
    float mtouch = 0, mkey = 0, human = 0.3f, ptouch = 0;
    float bow = 0, bswell = 0.45f, bgrit = 0.25f, bedge = 0.3f;
    float tube = 0.6f, ttune = 0, tring = 0.35f, buzz = 0, bpoint = 0.35f, btone = 0.45f, bgrain = 0.35f;
    float box = 0.1f, bsize = 0.5f, rattle = 0, rtone = 0.5f, motorHz = 4.2f, fans = 0.5f;
    float hdamp = 0, release = 1, dyn = 0.7f;
    float cents[12] = {}, tune = 0; int trans = 0;
    float age = 0.12f, spread = 0.35f; int serial = 7;
    float halo = 0, hswell = 0.45f, hshade = 0.3f; int hoct = 0;
};

struct Stroke {                                   // one hit, asked for by a key, a finger, a roll or a pattern
    int note = 60, ch = 0, wait = 0, up = 0;      // up: samples until the key counts as let go; 0 = when the key says so
    float vel = 0.8f, hard = 0, pan = 0, gain = 1, place = -1;      // place 0..1 = where a finger struck; -1 = the knob
    float side = 0;                               // the hand: -1 left, 1 right, 0 none
};

struct Bar {
    bool on = false, down = false, held = false;
    int note = 0, ch = 0, up = 0;
    float key = 60, f = 0, vel = 0, level = 0;
    float ratio[NM] = {}, t[NM] = {}, r[NM] = {};
    v4 x[2] = {}, y[2] = {}, c[2] = {}, s[2] = {}, g[2] = {};
    // the push
    int wait = 0, left = 0;
    float pc = 1, ps = 0, pcs = 1, psn = 0, area = 0, noise = 0;
    v4 kd = {};                                   // what the head takes from a ringing bar, a sample
    float click = 0, clickGo = 0, clickK = 0, clickC = 0.3f, cz = 0;
    // tube, membrane
    float tx = 0, ty = 0, tc = 0, ts = 0, tg = 0, tr = 0, tubeAmt = 0;
    float b1 = 0, b2 = 0, bh = 0;
    // bow, halo
    float bowEnv = 0, bowTo[4] = {};
    float hx[2] = {}, hy[2] = {}, hc[2] = {}, hs[2] = {}, ha = 0, hto = 0;
    float pl = 1, pr = 1, mul = -1, energy = 0;
    unsigned stamp = 0;
};

struct Bars {
    Ctl ctl;
    Expr expr[16];
    Rng rng;
    Bar bar[NB];
    float shape_[5][65];                          // how far each bending movement swings, from the middle to the end
    float kx[2] = {}, ky[2] = {}, kc[2] = {}, ks[2] = {};      // the frame's thump
    Biquad boxF[4], rat[2];
    float boxSeen = -1, ratSeen = -1, ratEnv = 0;
    float fan = 0, fanHz = 0, mgl = 1, mgr = 1, motorNow = 0;
    float dcl = 0, dcr = 0;                       // what a stolen bar leaves behind, faded out
    unsigned seq = 0;
    int sounding = 0;

    Bars()
    {
        // free bar: cosh + cos - sigma (sinh + sin), from the end inwards, scaled to 1 at the biggest place inside
        const double bl[5] = { 4.7300407, 7.8532046, 10.9956078, 14.1371655, 17.2787597 };
        for (int m = 0; m < 5; ++m)
        {
            const double b = bl[m], sg = (std::cosh(b) - std::cos(b)) / (std::sinh(b) - std::sin(b));
            double top = 0;
            for (int i = 0; i <= 64; ++i)
            {
                const double z = b * 0.5 * (1.0 - i / 64.0);                                    // from the end: 0 at i = 64
                // cosh z - sg sinh z written so that big z does not lose its digits
                const double v = 0.5 * ((1 - sg) * std::exp(z) + (1 + sg) * std::exp(-z)) + std::cos(z) - sg * std::sin(z);
                shape_[m][i] = (float)std::fabs(v);
                if (i <= 40) top = std::max(top, std::fabs(v));
            }
            for (int i = 0; i <= 64; ++i) shape_[m][i] = std::min(1.7f, (float)(shape_[m][i] / top));
        }
    }

    void reset(float sr)
    {
        ctl.sr = sr;
        rng.s = 0x2545F491u;
        for (auto& b : bar) b = Bar{};
        for (auto& e : expr) e = Expr{};
        const float hz[2] = { 92.0f, 178.0f }, t[2] = { 0.11f, 0.06f };
        for (int i = 0; i < 2; ++i)
        {
            const float a = 2 * kPi * hz[i] / sr, r = std::pow(10.0f, -3.0f / (t[i] * sr));
            kx[i] = ky[i] = 0; kc[i] = r * std::cos(a); ks[i] = r * std::sin(a);
        }
        for (auto& f : boxF) f.clear();
        for (auto& f : rat) f.clear();
        boxSeen = ratSeen = -1; ratEnv = 0; fan = fanHz = 0; mgl = mgr = 1; motorNow = 0; dcl = dcr = 0; sounding = 0; seq = 0;
    }

    static uint32_t hash(uint32_t a) { a ^= a >> 16; a *= 0x7feb352dU; a ^= a >> 15; a *= 0x846ca68bU; a ^= a >> 16; return a; }
    float quirk(int key, int what) const          // this bar's own fault, -1..1: always the same for one Serial No.
    {
        const uint32_t h = hash((uint32_t)(key + 1) * 7919u + (uint32_t)what * 104729u + (uint32_t)ctl.serial * 1299709u);
        const uint32_t g = hash(h ^ 0x9E3779B9u);
        return ((float)(h >> 8) + (float)(g >> 8)) * (1.0f / 16777216.0f) - 1.0f;
    }
    float swing(int m, float place) const { const float p = sat(place) * 64.0f; const int i = std::min(63, (int)p); return lerp(shape_[m][i], shape_[m][i + 1], p - (float)i); }

    // spectrum of a push of unit area that lasts z periods
    static float push(float z)
    {
        if (z < 0.02f) return 1.0f;
        if (std::fabs(z - 1.0f) < 0.01f) return 0.5f;
        return std::fabs(std::sin(kPi * z) / (kPi * z * (1.0f - z * z)));
    }

    void tuneBar(Bar& b)
    {
        const float sr = ctl.sr, f = b.f * b.mul;
        for (int k = 0; k < NM; ++k)
        {
            const float a = 2 * kPi * std::min(f * b.ratio[k], 0.48f * sr) / sr;
            b.c[k >> 2][k & 3] = b.r[k] * std::cos(a); b.s[k >> 2][k & 3] = b.r[k] * std::sin(a);
        }
        const float a = 2 * kPi * std::min(f * std::exp2(ctl.ttune / 1200.0f), 0.45f * sr) / sr;
        b.tc = b.tr * std::cos(a); b.ts = b.tr * std::sin(a);
        const float fh = f * std::exp2((float)ctl.hoct);
        for (int k = 0; k < 2; ++k)
        {
            const float h = 2 * kPi * std::min(fh * (k ? 1.0023f : 0.9977f), 0.2f * sr) / sr;
            b.hc[k] = std::cos(h); b.hs[k] = std::sin(h);
        }
    }
    void decays(Bar& b) { for (int k = 0; k < NM; ++k) b.r[k] = std::pow(10.0f, -3.0f / (std::max(0.006f, b.t[k]) * ctl.sr)); }

    Bar& take()                                   // a free bar, else the quietest let go, else the quietest
    {
        int best = 0; float bs = 1e9f;
        for (int i = 0; i < NB; ++i)
        {
            if (!bar[i].on) return bar[i];
            const float sc = bar[i].energy + (bar[i].down || bar[i].held ? 100.0f : 0.0f) + (bar[i].left > 0 ? 50.0f : 0.0f);
            if (sc < bs) { bs = sc; best = i; }
        }
        Bar& b = bar[best];
        const v4 z = b.y[0] + b.y[1];
        const float v = z[0] + z[1] + z[2] + z[3] + b.tubeAmt * b.tx;
        dcl += v * b.pl; dcr += v * b.pr;
        b = Bar{};
        return b;
    }

    void strike(const Stroke& h)
    {
        const Ctl& q = ctl;
        const float sr = q.sr;
        Bar* found = nullptr;                     // the bar this note already has: the stroke goes into what it is doing
        for (auto& b : bar) if (b.on && b.note == h.note && (b.ch == h.ch || !b.down)) { found = &b; break; }
        const bool again = found != nullptr;
        Bar& b = again ? *found : take();
        const int k = std::min(115, std::max(12, h.note + q.trans));
        const float key = (float)k, vel = clampf(h.vel, 0.01f, 1.0f);
        b.on = b.down = true; b.held = false; b.note = h.note; b.ch = h.ch; b.up = h.up; b.stamp = ++seq; b.key = key; b.vel = vel;
        const float hu = q.human;

        // which bar
        const float M = sat(q.morph + q.mtouch * (vel - 0.55f) * 1.8f + q.mkey * (key - 62.0f) / 26.0f);
        const Kind& A = kinds[q.kindA]; const Kind& B = kinds[q.kindB];
        const float ag = q.age * q.age;
        const float cents = q.tune + q.cents[k % 12] + ag * 16.0f * quirk(k, 0);
        b.f = 440.0f * std::exp2((key - 69.0f + cents * 0.01f) / 12.0f);
        const float slope = lerp(A.slope, B.slope, M), tubeOf = lerp(A.tube, B.tube, M);
        const float match = std::exp(-q.ttune * q.ttune / 900.0f);                               // a tube in tune drinks from the bar
        const float ringMul = std::exp2((60.0f - key) / slope + 3.0f * q.ring + 0.5f * ag * quirk(k, 1));
        const float hiRing = std::exp2(2.5f * q.oring), hiAmp = q.over < 0 ? 1.0f + q.over : std::exp2(2.3f * q.over);
        const float muted = std::exp2(-5.5f * q.dead);
        float amp[NM];
        for (int m = 0; m < NM; ++m)
        {
            float ra = std::exp(lerp(std::log(A.ratio[m]), std::log(B.ratio[m]), M));
            if (m) ra = std::exp(std::log(ra) * (1.0f + 0.30f * q.warp)) * (1.0f + 0.02f * q.age * quirk(k, 10 + m));
            b.ratio[m] = ra;
            amp[m] = lerp(A.amp[m], B.amp[m], M) * (m ? hiAmp * (1.0f + 0.7f * q.age * quirk(k, 20 + m)) : 1.0f);
            float t = std::exp(lerp(std::log(A.t60[m]), std::log(B.t60[m]), M)) * ringMul * (m ? hiRing : 1.0f - 0.35f * q.tube * tubeOf * match);
            t *= muted * (m ? std::exp2(-1.2f * q.dead) : 1.0f);
            b.t[m] = clampf(t, 0.008f, 40.0f);
        }
        b.tubeAmt = 1.7f * q.tube * tubeOf;
        b.tr = std::pow(10.0f, -3.0f / (std::max(0.03f, 0.05f * std::exp2(q.tring * 4.6f) * std::exp2((60.0f - key) / 30.0f)) * sr));
        b.tg = 1.0f - b.tr;
        decays(b);
        b.mul = std::exp2(expr[h.ch & 15].bend / 12.0f);
        tuneBar(b);

        // the mallet: how long it stays
        const float hard = clampf(q.hard + q.touch * (vel - 0.62f) * 0.9f + h.hard + 0.10f * hu * rng.bi() + (key - 60.0f) / 260.0f, 0.0f, 1.15f);
        const float soft = std::exp(lerp(std::log(A.soft), std::log(B.soft), M));
        const float secs = std::min(0.0045f * std::exp2(-5.2f * hard + 1.1f * (q.weight - 0.4f)) * soft * std::exp2((60.0f - key) / 48.0f), 0.70f / b.f);
        const int len = std::max(5, (int)(secs * sr));
        const float T = (float)len / sr;

        // where it lands
        float place = h.place >= 0 ? h.place : q.strike + q.ptouch * (vel - 0.55f) * 0.9f + 0.05f * h.side;
        place = sat(std::fabs(place + 0.45f * expr[h.ch & 15].slide + 0.10f * hu * rng.bi()));

        // loudness: Dynamics sets the range; one level whatever the mallet
        const float blow = 0.045f + 0.955f * std::pow(vel, 1.55f);
        const float even = std::pow(blow / 0.42f, -(1.0f - lerp(0.2f, 1.1f, q.dyn)));
        const float low = std::exp2((60.0f - clampf(key, 36.0f, 96.0f)) / 60.0f);
        const float even2 = std::pow(std::exp(lerp(std::log(A.t60[0]), std::log(B.t60[0]), M)) / 1.75f, -0.25f);      // short bars a little louder, long ones softer
        b.level = blow * even * even2 * low * h.gain * dB(3.0f * ag * quirk(k, 2) + 1.2f * hu * rng.bi());
        const float drive = b.level * q.mlevel * 0.62f / std::max(0.40f, push(b.f * T));
        const float nyq = 0.45f * sr;
        const float twist = 0.25f + 1.1f * std::fabs(place - 0.12f);
        for (int m = 0; m < NM; ++m)
        {
            const float w = m < 5 ? std::max(m ? 0.03f : 0.12f, swing(m, place)) : m < 7 ? twist : 0.3f + 0.7f * std::fabs(std::cos(9.0f * place));
            const float fm = b.f * b.ratio[m];
            const float fade = clampf((nyq - fm) / (0.12f * nyq), 0.0f, 1.0f);                    // the highest ones leave before they fold
            b.g[m >> 2][m & 3] = drive * amp[m] * w * fade * (1.0f + 0.35f * hu * rng.bi() * (m ? 1.0f : 0.15f));
        }
        b.wait = h.wait; b.left = len;
        const float a = 2 * kPi / (float)len;
        b.pc = 1; b.ps = 0; b.pcs = std::cos(a); b.psn = std::sin(a); b.area = 1.0f / (float)len;
        b.noise = q.stick * q.stick * 2.2f * (0.4f + 0.6f * sat(hard));
        const float keep = lerp(0.35f, 0.72f, sat(hard)), k0 = std::pow(lerp(0.72f, 0.9f, sat(hard)), 1.0f / (float)len), k1 = std::pow(keep, 1.0f / (float)len);
        b.kd = again ? (v4){ k0, k1, k1, k1 } : splat(1.0f);
        b.click = 0;
        const float cl = q.stick * q.stick * b.level * q.mlevel * (0.05f + 0.42f * sat(hard) * vel);
        b.clickC = clampf(onePole(900.0f * std::exp2(3.6f * sat(hard)), sr), 0.02f, 0.95f);
        b.clickK = std::exp(-1.0f / (lerp(0.0045f, 0.0016f, sat(hard)) * sr));
        b.bh = 0; b.clickGo = cl;

        const float thump = lerp(A.thump, B.thump, M) * q.weight * q.weight * vel * vel * q.mlevel * h.gain * 0.55f;
        ky[0] += thump; ky[1] += 0.6f * thump;

        // the bow and the halo start from where they are
        if (!again) { b.bowEnv = 0; b.ha = 0; const float p0 = rng.uni(), p1 = rng.uni(); b.hx[0] = std::cos(6.2832f * p0); b.hy[0] = std::sin(6.2832f * p0); b.hx[1] = std::cos(6.2832f * p1); b.hy[1] = std::sin(6.2832f * p1); }
        const float bl = b.level * 0.62f, ed = q.bedge;
        for (int m = 0; m < 4; ++m) b.bowTo[m] = bl * (m ? ed * std::sqrt(amp[m]) * (0.9f - 0.2f * (float)m) * clampf((nyq - b.f * b.ratio[m]) / (0.12f * nyq), 0.0f, 1.0f) : 0.9f);
        b.hto = (0.35f + 0.65f * vel) * h.gain * std::exp2((60.0f - std::max(key, 60.0f)) / 36.0f);

        const float pan = clampf(q.spread * clampf((key - 64.0f) / 30.0f, -1.0f, 1.0f) * 0.85f + h.pan + 0.06f * h.side, -1.0f, 1.0f);
        const float npl = std::sqrt(0.5f * (1 - pan)) * 1.4142f, npr = std::sqrt(0.5f * (1 + pan)) * 1.4142f;
        if (!again) { b.pl = npl; b.pr = npr; }                                    // a bar does not move while it rings
    }

    float releaseTime() const { return 0.045f * std::exp2(ctl.release * 6.4f); }                  // 45 ms .. 3.8 s; 100 = never
    void damp(Bar& b, float seconds)              // a hand or the felt lands on the bar
    {
        const float up = std::exp2((60.0f - b.key) / 48.0f);
        for (int k = 0; k < NM; ++k) b.t[k] = std::min(b.t[k], std::max(0.01f, seconds * up * (k ? 0.45f : 1.0f)));
        decays(b);
        tuneBar(b);
    }
    void letGo(Bar& b)
    {
        b.down = b.held = false; b.up = 0;
        if (ctl.release < 0.995f) damp(b, releaseTime());
    }
    void keyUp(int ch, int note, bool pedal)
    {
        for (auto& b : bar)
            if (b.on && b.down && !b.held && b.up == 0 && b.note == note && b.ch == ch) { if (pedal) b.held = true; else letGo(b); }
    }
    void pedalUp(int ch, bool all) { for (auto& b : bar) if (b.on && b.held && (all || b.ch == ch)) letGo(b); }
    void allOff(int ch, bool all, bool now)
    {
        for (auto& b : bar)
            if (b.on && (all || b.ch == ch)) { b.down = b.held = false; b.wait = 0; if (now) damp(b, 0.02f); else letGo(b); }
    }
    void handDamp(int keepNote)                   // the player's free hand: what rang before stops, unless its key is still down
    {
        const float s = 0.06f * std::exp2((1.0f - ctl.hdamp) * 5.5f);
        for (auto& b : bar) if (b.on && b.note != keepNote && !b.held && !b.down) damp(b, s);
    }

    template <bool Busy>
    void run(Bar& b, v4* L, v4* R, float* aL, float* aR, int n, float grit, bool tube, float* tb)
    {
        v4 X0 = b.x[0], Y0 = b.y[0], X1 = b.x[1], Y1 = b.y[1];
        const v4 C0 = b.c[0], S0 = b.s[0], C1 = b.c[1], S1 = b.s[1], G0 = b.g[0], G1 = b.g[1], PL = splat(b.pl), PR = splat(b.pr);
        const v4 K1 = splat(b.kd[1]);
        float tx = b.tx, ty = b.ty;
        const float tc = b.tc, ts = b.ts, tg = b.tg, ta = b.tubeAmt, pl = b.pl, pr = b.pr;
        for (int i = 0; i < n; ++i)
        {
            if (Busy)
            {
                float f = 0;
                if (b.wait > 0) --b.wait;
                else if (b.left > 0)
                {
                    if (b.clickGo > 0) { b.click += b.clickGo; b.clickGo = 0; }
                    const float t = b.pc * b.pcs - b.ps * b.psn; b.ps = b.pc * b.psn + b.ps * b.pcs; b.pc = t;
                    f = b.area * (1.0f - b.pc) * (1.0f + b.noise * rng.bi());
                    --b.left;
                    const v4 kd = b.kd;
                    X0 *= kd; Y0 *= kd; X1 *= K1; Y1 *= K1;
                }
                float direct = 0;
                if (b.click > 1e-5f) { b.cz += b.clickC * (b.click * rng.bi() - b.cz); b.click *= b.clickK; direct = b.cz; }
                else b.click = 0;
                if (grit > 0) { const float w = rng.bi() * grit; f += w; b.bh += 0.25f * (w - b.bh); direct += b.level * 9.0f * (w - b.bh); }
                const v4 F = splat(f);
                const v4 t0 = X0 * C0 - Y0 * S0 + F * G0; Y0 = X0 * S0 + Y0 * C0; X0 = t0;
                const v4 t1 = X1 * C1 - Y1 * S1 + F * G1; Y1 = X1 * S1 + Y1 * C1; X1 = t1;
                aL[i] += direct * pl; aR[i] += direct * pr;
            }
            else
            {
                const v4 t0 = X0 * C0 - Y0 * S0; Y0 = X0 * S0 + Y0 * C0; X0 = t0;
                const v4 t1 = X1 * C1 - Y1 * S1; Y1 = X1 * S1 + Y1 * C1; X1 = t1;
            }
            const v4 z = Y0 + Y1;
            L[i] += z * PL; R[i] += z * PR;
            if (tube)
            {
                const float t = tx * tc - ty * ts + tg * Y0[0]; ty = tx * ts + ty * tc; tx = t;
                tb[i] = tx;
                aL[i + TICK] += ta * tx * pl; aR[i + TICK] += ta * tx * pr;
            }
        }
        b.x[0] = X0; b.y[0] = Y0; b.x[1] = X1; b.y[1] = Y1; b.tx = tx; b.ty = ty;
    }

    // n samples, n <= TICK, stereo
    void render(float* outL, float* outR, int n)
    {
        const Ctl& q = ctl;
        const float sr = q.sr;
        v4 L[TICK], R[TICK];
        float aL[2 * TICK] = {}, aR[2 * TICK] = {};                  // [0]: clicks, buzz, halo; [TICK]: tubes, which the motor moves
        std::memset(L, 0, sizeof L); std::memset(R, 0, sizeof R);
        sounding = 0;
        const bool tube = q.tube > 0.003f, halo = q.halo > 0.001f;
        const float haloG = q.halo * q.halo * 0.36f, hOn = 1 - std::exp(-(float)n / ((0.004f + q.hswell * q.hswell * 2.2f) * sr));
        const float hOff = 1 - std::exp(-(float)n / ((0.08f + 0.5f * q.hswell * q.hswell + 0.35f) * sr));
        const float h2 = 0.9f * q.hshade, h3 = 0.9f * q.hshade * q.hshade;
        const float bowK = 1 - std::exp(-(float)n / ((0.006f + q.bswell * q.bswell * 1.8f) * sr));
        const float buzzF = 2.0f * std::sin(kPi * std::min(0.16f, 700.0f * std::exp2(2.6f * q.btone) / sr)), thr = 0.02f + 0.55f * q.bpoint * q.bpoint;
        for (int j = 0; j < NB; ++j)
        {
            Bar& b = bar[j];
            if (!b.on) continue;
            ++sounding;
            if (b.up > 0 && (b.up -= n) <= 0) { b.up = 0; letGo(b); }
            const Expr& e = expr[b.ch & 15];
            const float mul = std::exp2(e.bend * (1.0f / 12.0f));
            if (std::fabs(mul - b.mul) > 2e-5f) { b.mul = mul; tuneBar(b); }
            float grit = 0;
            v4 cSave = b.c[0], sSave = b.s[0];
            float tb[TICK];
            const bool bowing = q.bow > 0.003f && b.down;
            if (bowing)
            {
                b.bowEnv += bowK * (1 - b.bowEnv);
                const float lv = q.bow * (1.0f + 0.8f * e.press) * b.bowEnv;
                for (int m = 0; m < 4; ++m)
                {
                    const float to = lv * b.bowTo[m];
                    float x = b.x[0][m]; const float y = b.y[0][m], am = std::sqrt(x * x + y * y);
                    if (am < to)
                    {
                        if (am < 0.01f * to) b.x[0][m] = x + 0.004f * to;
                        const float h = 1.0f + std::min(0.02f, 0.012f * (to - am) / (am + 0.02f * to + 1e-7f)) + (1.0f - b.r[m]);      // spread over the tick
                        b.c[0][m] *= h; b.s[0][m] *= h;
                    }
                }
                grit = q.bgrit * q.bgrit * lv * 0.010f;
            }
            else if (b.bowEnv > 0) b.bowEnv = 0;
            if (b.wait > 0 || b.left > 0 || b.click > 0 || grit > 0) run<true>(b, L, R, aL, aR, n, grit, tube, tb);
            else run<false>(b, L, R, aL, aR, n, 0, tube, tb);
            if (bowing) { b.c[0] = cSave; b.s[0] = sSave; }

            if (q.buzz > 0.003f && tube)                                // the membrane listens to the tube
            {
                const float g = q.buzz * 5.0f, rough = q.bgrain * 1.6f;
                for (int i = 0; i < n; ++i)
                {
                    const float u = tb[i], over = std::fabs(u) - thr * 0.5f;
                    float v = over > 0 ? shape(over * 7.0f) * (u > 0 ? 1.0f : -0.35f) * (1.0f + rough * rng.bi()) : 0.0f;
                    b.b2 += buzzF * b.b1;
                    const float hp = v - b.b2 - 0.55f * b.b1;
                    b.b1 += buzzF * hp;
                    v = b.b1 * g * 0.20f;
                    aL[i] += v * b.pl; aR[i] += v * b.pr;
                }
            }
            const float hWas = b.ha;
            if (halo || b.ha > 0)
            {
                const float to = halo && b.down ? b.hto * (1.0f + 0.6f * e.press) : 0.0f;
                b.ha += (to > b.ha ? hOn : hOff) * (to - b.ha);
                if (b.ha < 1e-5f && to == 0) b.ha = 0;
                const float st = (b.ha - hWas) / (float)n;
                for (int k = 0; k < 2; ++k)
                {
                    float X = b.hx[k], Y = b.hy[k], A = hWas;
                    const float c = b.hc[k], s = b.hs[k];
                    float* o = k ? aR : aL; float* p = k ? aL : aR;
                    for (int i = 0; i < n; ++i)
                    {
                        A += st;
                        const float w = (Y * (1 + h2 * X) + h3 * Y * (0.75f - Y * Y)) * A * haloG, t = X * c - Y * s;
                        Y = X * s + Y * c; X = t;
                        o[i] += w; p[i] += 0.35f * w;
                    }
                    const float r = 1.5f - 0.5f * (X * X + Y * Y);
                    b.hx[k] = X * r; b.hy[k] = Y * r;
                }
            }
            const v4 en = b.x[0] * b.x[0] + b.y[0] * b.y[0] + b.x[1] * b.x[1] + b.y[1] * b.y[1];
            b.energy = en[0] + en[1] + en[2] + en[3];
            if (b.energy + b.tx * b.tx + b.ty * b.ty < 4e-10f && b.left == 0 && b.wait == 0 && b.ha == 0 && !(bowing && b.bowEnv < 0.9f)) b = Bar{};
        }

        // the motor turns the fans: it runs up and down with its own weight
        motorNow += (q.motor - motorNow) * std::min(1.0f, (float)n / (0.05f * sr));
        fanHz += (q.motorHz - fanHz) * std::min(1.0f, (float)n / (0.35f * sr));
        fan += fanHz * (float)n / sr; fan -= std::floor(fan);
        const float d = motorNow * 0.88f, up = 1 + 0.35f * motorNow;
        const float tl = up * (1 - d * (0.5f + 0.5f * sinT(fan))), tr = up * (1 - d * (0.5f + 0.5f * sinT(fan + 0.5f * q.fans)));
        const float dl = (tl - mgl) / (float)n, dr = (tr - mgr) / (float)n;

        const bool box = q.box > 0.003f, rattle = q.rattle > 0.003f;
        if (box && std::fabs(q.bsize - boxSeen) > 0.002f)
        {
            boxSeen = q.bsize;
            const float hz[4] = { 112, 196, 335, 610 }, m = std::exp2((0.5f - q.bsize) * 1.8f);
            for (int i = 0; i < 4; ++i)
            {
                const float w = 2 * kPi * hz[i] * m / sr, al = std::sin(w) / (2 * 3.2f), nn = 1 / (1 + al);
                boxF[i].b0 = al * nn; boxF[i].b1 = 0; boxF[i].b2 = -al * nn; boxF[i].a1 = -2 * std::cos(w) * nn; boxF[i].a2 = (1 - al) * nn;
            }
        }
        if (rattle && std::fabs(q.rtone - ratSeen) > 0.002f)
        {
            ratSeen = q.rtone;
            for (int i = 0; i < 2; ++i)
            {
                const float w = 2 * kPi * std::min(0.4f * sr, 1500.0f * std::exp2(2.0f * q.rtone) * (i ? 1.63f : 1.0f)) / sr, al = std::sin(w) / (2 * 5.0f), nn = 1 / (1 + al);
                rat[i].b0 = al * nn; rat[i].b1 = 0; rat[i].b2 = -al * nn; rat[i].a1 = -2 * std::cos(w) * nn; rat[i].a2 = (1 - al) * nn;
            }
        }
        const float dq = std::exp(-1.0f / (0.004f * sr)), rk = timeCoef(0.09f, sr);
        for (int i = 0; i < n; ++i)
        {
            mgl += dl; mgr += dr;
            const v4 a = L[i], b = R[i];
            float m = 0;
            for (int j = 0; j < 2; ++j) { const float t = kx[j] * kc[j] - ky[j] * ks[j]; ky[j] = kx[j] * ks[j] + ky[j] * kc[j]; kx[j] = t; m += t; }
            dcl *= dq; dcr *= dq;
            float l = (a[0] + aL[i + TICK]) * mgl + a[1] + a[2] + a[3], r = (b[0] + aR[i + TICK]) * mgr + b[1] + b[2] + b[3];
            const float mono = 0.5f * (l + r) + m;
            if (box) { const float v = (boxF[0].run(mono) + 0.8f * boxF[1].run(mono) - 0.7f * boxF[2].run(mono) + 0.5f * boxF[3].run(mono)) * q.box * 1.6f; m += v; }
            if (rattle)
            {
                const float p = std::fabs(mono);
                ratEnv += (p > ratEnv ? 0.05f : rk) * (p - ratEnv);
                const float hit = rng.uni() < ratEnv * q.rattle * 0.10f ? rng.bi() * (0.3f + ratEnv) * 14.0f * q.rattle : 0.0f;
                m += rat[0].run(hit) + 0.7f * rat[1].run(hit);
            }
            outL[i] = l + aL[i] + m + dcl; outR[i] = r + aR[i] + m + dcr;
        }
        for (int j = 0; j < 2; ++j) if (std::fabs(kx[j]) + std::fabs(ky[j]) < 1e-7f) kx[j] = ky[j] = 0;
    }
};

}  // namespace mz

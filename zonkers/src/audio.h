// audio.h - every sound is made at startup from sines and noise and mixed by hand into waveOut. The band plays from the same tin.
#pragma once
#include <stddef.h>
#include "rules.h"
#include <windows.h>
#include <mmsystem.h>

// A small band that never plays the same night twice: walking bass, a wobbly organ, vibraphone, brushes. More of them join as it gets worse.
struct Band {
    static const int RATE = 44100;
    volatile float want = .2f, muffle = 0;
    volatile int boss = 0;
    float heat = .2f, mf = 0, lpL = 0, lpR = 0;
    u32 r = 4242;
    int step = 0, bar = 0, root = 0, chord = 0, left = 0;
    float bpm = 112, seedMel = 0;
    struct Note {
        int kind; // 0 bass, 1 organ, 2 vibes, 3 kick, 4 snare, 5 hat, 6 theremin
        float f, t, len, v, pan, ph, ph2, lp;
    };
    std::vector<Note> n;
    float th = 0, thF = 440, thA = 0, thWant = 440;
    int mel[16];
    float R() { return rnd01(r); }
    static float hz(int k) { return 55.0f * powf(2, k / 12.0f); } // 0 is a low A
    void add(int kind, float f, float len, float v, float pan) {
        if (n.size() < 40) n.push_back({ kind, f, 0, len, v, pan, 0, 0, 0 });
    }
    void tick() { // sixteen of these to a bar, and it swings
        static const int CH[8] = { 0, 0, 5, 5, 8, 7, 0, 7 };            // a minor thing that keeps slipping
        static const int SC[7] = { 0, 2, 3, 5, 7, 8, 11 }; // harmonic minor: spooky for free
        float h = heat;
        if (step == 0) {
            if (bar % 8 == 0)
                for (int& m : mel) m = R() < .45f ? -1 : (int)(R() * 7) + (R() < .4f ? 7 : 0);
            chord = CH[bar % 8];
            if (bar % 16 == 0) root = (int)(R() * 4) - 1;
        }
        int b = root + chord;
        if (boss) b = root + (bar % 4 == 3 ? 1 : 0);
        // bass
        if (step % 4 == 0 || (h > .4f && step % 4 == 2 && R() < .6f) || (boss && step % 2 == 0)) {
            static const int W[4] = { 0, 7, 10, 12 };
            int w = step % 16 == 0 ? 0 : step == 12 ? (R() < .5f ? 11 : -1) : W[(int)(R() * 4)];
            if (boss) w = step % 8 == 6 ? 12 : 0;
            add(0, hz(b + w), .22f, .50f, 0);
        }
        // organ stabs off the beat
        if (h > .15f && (step == 6 || step == 14 || (h > .55f && step == 3))) {
            int t3 = chord == 5 || chord == 0 ? 3 : 4;
            for (int k : { 12, 12 + t3, 19, h > .5f ? 22 : 24 }) add(1, hz(b + 12 + k), .11f + .06f * R(), .085f, -.25f);
        }
        // vibraphone tune
        int m = mel[step];
        if (step % 2 == 0 && m >= 0 && (bar % 4 != 3 || h > .5f)) add(2, hz(root + 36 + SC[m % 7] + 12 * (m / 7)), 1.1f, .10f + .05f * h, .3f);
        // drums
        if (h > .25f) {
            if (step == 0 || step == 10 || (h > .7f && step == 7)) add(3, 0, .25f, .8f, 0);
            if (step == 4 || step == 12 || (h > .8f && step == 15)) add(4, 0, .2f, .33f, .08f);
        }
        if (step % 2 == 0 || (h > .5f && R() < .7f)) add(5, 0, .05f + .06f * (step == 14), .05f + .07f * (step % 4 == 2) + .05f * h, .35f);
        // and something that whines when it gets late
        if (step % 8 == 0) {
            thWant = hz(root + 36 + SC[(int)(R() * 7)] + (R() < .3f ? 12 : 0));
            thA = (boss || (h > .6f && bar % 4 >= 2)) ? .05f : 0;
        }
        step = (step + 1) & 15;
        if (!step) bar++;
        float beat = 60.0f / (bpm + 34 * h + 14 * (boss != 0)) * .25f, sw = step & 1 ? 1.16f : .84f;
        left = (int)(beat * sw * RATE);
    }
    void render(float& l, float& rr) {
        if (left-- <= 0) {
            heat += clampf(want - heat, -.06f, .06f);
            tick();
        }
        l = rr = 0;
        const float dt = 1.0f / RATE;
        for (size_t i = 0; i < n.size(); i++) {
            Note& q = n[i];
            float x = 0, t = q.t;
            q.ph += q.f * dt;
            if (q.ph > 1) q.ph -= 1;
            switch (q.kind) {
            case 0: {
                float s = q.ph < .5f ? 4 * q.ph - 1 : 3 - 4 * q.ph;
                q.lp += (s + .4f * (q.ph < .3f ? 1 : -1) * expf(-t * 18) - q.lp) * .10f;
                x = q.lp * expf(-t * 5) * tmin(1.0f, t * 300);
                break;
            }
            case 1:
                x = (sinf(2 * PI * q.ph) + .6f * sinf(4 * PI * q.ph) + .35f * sinf(6 * PI * q.ph + sinf(t * 40) * .5f)) * tmin(1.0f, t * 200) * (t > q.len - .02f ? tmax(0.0f, (q.len - t) * 50) : 1);
                break;
            case 2: x = (sinf(2 * PI * q.ph) + .30f * sinf(2 * PI * q.ph * 4) * expf(-t * 14)) * expf(-t * 4) * (1 + .3f * sinf(2 * PI * 5.5f * t)); break;
            case 3: {
                q.ph2 += (48 + 110 * expf(-t * 32)) * dt;
                x = sinf(2 * PI * q.ph2) * expf(-t * 13);
                break;
            }
            case 4: {
                float w = R() * 2 - 1;
                q.lp += (w - q.lp) * .5f;
                x = q.lp * expf(-t * 20) + .4f * sinf(2 * PI * 190 * t) * expf(-t * 26);
                break;
            }
            case 5: {
                float w = R() * 2 - 1;
                q.lp += (w - q.lp) * .35f;
                x = (w - q.lp) * expf(-t * 60);
                break;
            }
            }
            q.t += dt;
            x *= q.v;
            l += x * (1 - tmax(0.0f, q.pan));
            rr += x * (1 + tmin(0.0f, q.pan));
            if (q.t > q.len + (q.kind == 0 ? .3f : 0)) n[i] = n.back(), n.pop_back(), i--;
        }
        thF += (thWant - thF) * .00006f;
        th += thF * (1 + .012f * sinf(bar + step * .1f + left * dt * 36)) * dt;
        if (th > 1) th -= 1;
        static float a = 0;
        a += (thA - a) * .00005f;
        float w = sinf(2 * PI * th) * a;
        l += w * .7f;
        rr += w;
        mf += (muffle - mf) * .0004f;
        float k = lerpf(1, .05f, mf);
        lpL += (l - lpL) * k;
        lpR += (rr - lpR) * k;
        l = lpL;
        rr = lpR;
    }
};

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice {
        const std::vector<float>* s;
        double pos, rate;
        float l, r, lp, zl;
        int id;
    };
    std::vector<float> snd[S_COUNT];
    std::vector<Voice> voices;
    CRITICAL_SECTION cs;
    HWAVEOUT dev;
    WAVEHDR hdr[BUFS];
    short buf[BUFS][N * 2];
    HANDLE ev, th;
    volatile bool quit;
    bool ok = false;
    volatile float volume = 1, musicVol = .6f, speed = 0, rain = 0, night = 1;
    float w1 = 0, w2 = 0, sm = 0, gust = .4f, rn = 0, cr = 0, cph = 0, crT = 0;
    u32 r = 99991;
    Band band;

    float n() { return rnd01(r) * 2 - 1; }
    template <class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE));
        size_t m = snd[id].size();
        float pk = 1e-6f;
        for (size_t i = 0; i < m; i++) {
            snd[id][i] = f(i / (float)RATE);
            pk = tmax(pk, fabsf(snd[id][i]));
        }
        for (size_t i = 0; i < m; i++) snd[id][i] *= tmin(1.0f, (m - i) / 400.0f) / pk;
    }
    void synth() {
        float a = 0, b = 0, c = 0;
        auto S = [](float f, float t) { return sinf(2 * PI * f * t); };
        auto Z = [&] { a = b = c = 0; };
        auto lp = [&](float& s, float k) {
            s += (n() - s) * k;
            return s;
        };
        auto seq = [&](float t, std::initializer_list<float> f, float d) { // a few notes one after another
            int i = tmin((int)(t / d), (int)f.size() - 1);
            float q = t - i * d;
            return (S(f.begin()[i], t) + .3f * S(f.begin()[i] * 2, t)) * expf(-q * 9) * tmin(1.0f, q * 400);
        };
        make(S_NAIL, .14f, [&](float t) { return lp(a, .55f) * expf(-t * 60) + S(260 - 900 * t, t) * expf(-t * 40) * .7f + S(2900, t) * expf(-t * 90) * .3f; });
        Z();
        make(S_PLATE, .3f, [&](float t) { return (lp(a, .2f) * .8f) * sinf(PI * t / .3f) + S(1750, t) * .25f * expf(-t * 14); });
        make(S_SMASH, .5f, [&](float t) { return n() * expf(-t * 40) * .7f + (S(3150, t) + S(4270, t) * .8f + S(5530, t) * .6f + S(2230, t) * .7f) * .3f * expf(-t * 13) * (1 + .5f * S(31, t)); });
        make(S_ZAP, .35f, [&](float t) { return ((fmodf(t * 118, 1.0f) < .3f ? 1 : -.4f) * (.5f + .5f * n()) + n() * .4f) * expf(-t * 10); });
        Z();
        make(S_BOWL, .7f, [&](float t) { return lp(a, .05f) * 3 * expf(-t * 5) * (1 + .5f * S(17, t)) + S(75 - 20 * t, t) * expf(-t * 9); });
        make(S_PINS, .4f, [&](float t) { return (S(820, t) + .8f * S(1310, t) + .5f * S(2110, t)) * expf(-t * 22) + (t > .06f ? S(990, t) * expf(-(t - .06f) * 26) : 0) + n() * expf(-t * 90) * .7f; });
        Z();
        make(S_ROCKET, .9f, [&](float t) { return lp(a, .3f) * tmin(1.0f, t * 30) * expf(-t * 4) + S(900 + 1300 * t, t) * .3f * expf(-t * 3); });
        Z();
        make(S_BOOM, 1.2f, [&](float t) {
            float x = n();
            b += (x - b) * (.02f + .25f * expf(-t * 12));
            c += (x - c) * .015f;
            return b * expf(-t * 6) * 2 + c * expf(-t * 3) * 3 + S(70 - 25 * t, t) * expf(-t * 7);
        });
        Z();
        make(S_RECORD, .5f, [&](float t) { return S(180 + 380 * t * t * 4 + 40 * S(9, t), t) * sinf(PI * t / .5f) * .6f + (n() > .985f ? n() : 0) * .8f; });
        make(S_PECK, .09f, [&](float t) { return (S(1250 - 5000 * t, t) + .4f * n()) * expf(-t * 60); });
        make(S_THUMP, .4f, [&](float t) { return S(58 + 90 * expf(-t * 30), t) * expf(-t * 9) * 1.4f + n() * expf(-t * 70) * .3f; });
        Z();
        make(S_SPLAT, .35f, [&](float t) { return lp(a, .22f) * 2 * expf(-t * 16) + S(240 - 500 * t, t) * expf(-t * 14) * .8f + (t > .1f ? S(520 + 900 * (t - .1f), t) * expf(-(t - .1f) * 30) * .4f : 0); });
        make(S_BEES, .7f, [&](float t) { return ((fmodf(t * (205 + 14 * S(5, t)), 1.0f) - .5f) + (fmodf(t * (231 + 11 * S(7, t)), 1.0f) - .5f)) * sinf(PI * t / .7f); });
        make(S_HIT, .07f, [&](float t) { return (S(420 - 2000 * t, t) + .6f * n()) * expf(-t * 65); });
        make(S_KILL, .28f, [&](float t) { return (S(300 + 1500 * t, t) * .8f + S(150, t)) * expf(-t * 18) + n() * expf(-t * 45) * .6f; });
        make(S_GEM, .16f, [&](float t) { return (S(1320, t) + .4f * S(2640, t)) * expf(-t * 24); });
        make(S_COIN, .35f, [&](float t) { return (S(t < .06f ? 1568.0f : 2093.0f, t) + .3f * S(4186, t)) * expf(-t * 10); });
        Z();
        make(S_EAT, .5f, [&](float t) { return lp(a, .3f) * 1.6f * tmax(0.0f, S(9, t)) * expf(-t * 3) + S(120 + 60 * S(9, t), t) * .3f * expf(-t * 5); });
        make(S_LEVEL, .8f, [&](float t) { return seq(t, { 523, 659, 784, 988, 1319 }, .075f); });
        make(S_PICK, .25f, [&](float t) { return seq(t, { 784, 1175 }, .06f); });
        make(S_NO, .22f, [&](float t) { return (S(130, t) > 0 ? 1 : -1) * expf(-t * 13) * .5f; });
        make(S_CHEST, 1.3f, [&](float t) { return seq(t, { 392, 494, 587, 784, 740, 784, 988, 1175, 1568 }, .09f); });
        make(S_EVOLVE, 1.5f, [&](float t) { return (S(220 + 660 * smooth(0, .8f, t), t) + S(331 + 990 * smooth(0, .8f, t), t) * .7f) * tmin(1.0f, t * 6) * expf(-tmax(0.0f, t - .8f) * 5) + (t > .8f ? (S(1760, t) + S(2217, t) + S(2637, t)) * .4f * expf(-(t - .8f) * 5) : 0); });
        Z();
        make(S_JUMP, .18f, [&](float t) { return lp(a, .2f) * expf(-t * 25) + S(170 + 700 * t, t) * .5f * expf(-t * 14); });
        Z();
        make(S_DASH, .38f, [&](float t) { return (n() - lp(a, .2f + t)) * .0f + a * expf(-t * 8) * tmin(1.0f, t * 60) * 2 + S(320 - 500 * t, t) * .25f * expf(-t * 9); });
        Z();
        make(S_LAND, .25f, [&](float t) { return lp(a, .08f) * 3 * expf(-t * 25) + S(62, t) * expf(-t * 30); });
        Z();
        make(S_STEP, .10f, [&](float t) { return lp(a, .16f) * expf(-t * 48); });
        Z();
        make(S_SLAM, .9f, [&](float t) { return lp(a, .05f) * 4 * expf(-t * 8) + S(85 - 60 * t, t) * 1.3f * expf(-t * 7); });
        Z();
        make(S_HOOK, .3f, [&](float t) { return (n() - lp(a, .3f)) * expf(-t * 30) * .6f + S(480 + 1700 * t, t) * .3f * expf(-t * 11) + S(160, t) * expf(-t * 40); });
        Z();
        make(S_HURT, .4f, [&](float t) { return lp(a, .25f) * expf(-t * 16) * 1.6f + S(150 - 170 * t, t) * expf(-t * 9) + (S(233, t) > 0 ? .25f : -.25f) * expf(-t * 12); });
        make(S_DEAD, 2.6f, [&](float t) { return (S(196 - 60 * t + 6 * S(6, t), t) + .6f * S(233 - 72 * t, t) + .5f * S(98 - 30 * t, t)) * expf(-t * 1.5f); });
        make(S_TOAST, .3f, [&](float t) { return S(1850, t) * expf(-t * 30) * .8f + n() * expf(-t * 100) + S(210 + 900 * t, t) * expf(-t * 16) * .6f; });
        make(S_RING, 1.1f, [&](float t) { return (S(2050, t) + .7f * S(2570, t)) * (S(24, t) > 0 ? 1 : .25f) * expf(-tmax(0.0f, t - .7f) * 9); });
        make(S_CRASH, .6f, [&](float t) { return n() * expf(-t * 30) + (S(340, t) + .7f * S(911, t) + .5f * S(1533, t) + .4f * S(2470, t)) * .4f * expf(-t * 11) + S(80, t) * expf(-t * 22); });
        Z();
        make(S_STOMP, 1.0f, [&](float t) { return S(52 - 18 * t, t) * expf(-t * 5) * 1.5f + lp(a, .04f) * 4 * expf(-t * 9); });
        make(S_CHOMP, .16f, [&](float t) { return (n() * .8f + S(900, t) + .6f * S(1430, t)) * expf(-t * 55) + (t > .055f ? (n() * .6f + S(760, t)) * expf(-(t - .055f) * 60) : 0); });
        make(S_JINGLE, 2.4f, [&](float t) { return seq(t, { 1047, 1319, 1568, 1319, 1175, 1397, 1760, 1397, 1319, 1568, 2093, 1976, 1661, 1568, 1480, 1047 }, .145f) * (1 + .35f * S(6.3f, t)); });
        make(S_GONG, 3.0f, [&](float t) { return (S(98, t) + .7f * S(147.6f, t) + .5f * S(233, t) + .35f * S(311, t) * expf(-t * 2) + .2f * S(587, t) * expf(-t * 4)) * expf(-t * 1.4f) * tmin(1.0f, t * 90); });
        Z();
        make(S_STATIC, .5f, [&](float t) { return (n() > .2f ? 1 : -1) * n() * (S(13, t) > -.3f ? 1 : .2f) * sinf(PI * t / .5f) + S(3000 - 3000 * t, t) * .2f; });
        Z();
        make(S_SUCK, 1.3f, [&](float t) { return ((n() * .3f + lp(a, .12f) * 1.6f) + S(330 + 60 * t, t) * .25f) * sinf(PI * t / 1.3f); });
        make(S_UI, .05f, [&](float t) { return (S(620, t) + .3f * n()) * expf(-t * 75); });
        make(S_BUY, .6f, [&](float t) { return n() * expf(-t * 80) * .6f + (t > .08f ? (S(1975, t) + .7f * S(2637, t)) * expf(-(t - .08f) * 9) : 0); });
        Z();
        make(S_WHOOSH, .5f, [&](float t) { return lp(a, .04f + .3f * sinf(PI * t / .5f)) * sinf(PI * t / .5f); });
        Z();
        make(S_GEYSER, 1.6f, [&](float t) { return (n() - lp(a, .15f)) * tmin(1.0f, t * 20) * expf(-t * 2) + S(140 + 200 * t, t) * .3f * expf(-t * 6); });
        Z();
        make(S_STRETCH, .42f, [&](float t) { return (n() - lp(a, .5f)) * (fmodf(t * (38 + 60 * t), 1.0f) < .22f ? 1 : .12f) * sinf(PI * t / .42f) + S(150 + 260 * t, t) * .15f * sinf(PI * t / .42f); });
        Z();
        make(S_TWANG, .34f, [&](float t) { return (S(196 + 24 * S(27, t), t) + .5f * S(395 + 30 * S(27, t), t)) * expf(-t * 15) + lp(a, .5f) * expf(-t * 55) * 1.2f + lp(b, .15f) * sinf(PI * tmin(1.0f, t * 4)) * expf(-t * 9) * .6f; });
        auto shot = [&](float t, float body, float crack, float tail) { // a crack, a push of air, and the street answering
            float x = n();
            a += (x - a) * (.05f + .75f * expf(-t * crack));
            b += (x - b) * .035f;
            c += (x - c) * .12f;
            float echo = t > .09f ? c * expf(-(t - .09f) * tail) * .55f : 0;
            return a * expf(-t * crack * .45f) * 1.5f + S(body * expf(-t * 7) + 38, t) * expf(-t * 15) * 1.3f + b * expf(-t * 12) * 3 + echo;
        };
        Z();
        make(S_REVOLVER, .95f, [&](float t) { return shot(t, 150, 60, 5.5f); });
        Z();
        make(S_RIFLE, 1.8f, [&](float t) { return shot(t, 95, 38, 2.6f) + (t > .22f ? b * expf(-(t - .22f) * 3) * 1.2f : 0); });
        Z();
        make(S_MP9, .30f, [&](float t) { return shot(t, 210, 95, 14) + S(1350, t) * expf(-t * 70) * .25f; });
        make(S_CLICK, .09f, [&](float t) { return (n() * .6f + S(2300, t) * .5f + S(1240, t) * .5f) * expf(-t * 95) + (t > .045f ? (n() * .5f + S(1700, t) * .5f) * expf(-(t - .045f) * 130) : 0); });
        make(S_LOAD, .24f, [&](float t) { return (n() * .7f + S(620, t) + .6f * S(1480, t)) * expf(-t * 60) + (t > .10f ? (n() + S(940, t) + .5f * S(2250, t)) * expf(-(t - .10f) * 50) : 0); });
        Z();
        make(S_BOLT, .36f, [&](float t) { return (n() * .6f + S(1100, t)) * expf(-t * 70) + lp(a, .45f) * (t > .05f && t < .15f ? .5f : 0) + (t > .20f ? (n() * .8f + S(780, t) + .6f * S(1900, t)) * expf(-(t - .20f) * 48) : 0); });
        make(S_TINK, .30f, [&](float t) { return (S(3900, t) + .6f * S(6150, t) + .35f * S(2480, t)) * expf(-t * 22) + (t > .10f ? .5f * S(4200, t) * expf(-(t - .10f) * 34) : 0); });
        Z();
        make(S_RICO, .42f, [&](float t) { return S(2500 - 1900 * t - 900 * t * t, t) * expf(-t * 8) * (1 + .3f * S(31, t)) * .8f + n() * expf(-t * 70); });
        make(S_PING, .40f, [&](float t) { return (S(1865, t) + .6f * S(2794, t) + .3f * S(4699, t)) * expf(-t * 13) + n() * expf(-t * 120) * .5f; });
        make(S_GLASS, .60f, [&](float t) { return n() * expf(-t * 48) + (S(3720, t) + .8f * S(4890, t) + .6f * S(6310, t) + .5f * S(2950, t)) * .35f * expf(-t * 11) * (n() > -.3f ? 1 : .2f); });
        Z();
        make(S_QUACK, .34f, [&](float t) { // the squeaky kind
            float f0 = t < .15f ? 620 + 1100 * t : 900 - 1400 * (t - .15f), w = fmodf(t * f0, 1.0f) - .5f;
            a += (w - a) * .35f;
            return a * sinf(PI * tmin(1.0f, t / .15f)) * (t < .15f ? 1 : 0) * 1.2f + (t >= .15f ? a * sinf(PI * (t - .15f) / .19f) : 0) + n() * .04f;
        });
        make(S_ALARM, .26f, [&](float t) { return ((S(784, t) > 0 ? 1 : -1) * .5f + S(988, t)) * tmin(1.0f, t * 90) * smooth(.26f, .22f, t); });
        make(S_BOING, .70f, [&](float t) { return (S(130 + 150 * t + 34 * S(13 - 6 * t, t), t) + .5f * S(262 + 300 * t + 60 * S(13 - 6 * t, t), t)) * expf(-t * 5) * tmin(1.0f, t * 150); });
        Z();
        make(S_HORN, .9f, [&](float t) { // two notes on a dented trumpet
            float f0 = t < .22f ? 294 : 440, u = t < .22f ? t : t - .22f, w = fmodf(t * f0, 1.0f) * 2 - 1, v = fmodf(t * f0 * 1.007f, 1.0f) * 2 - 1;
            a += ((w + v) * .5f - a) * (.10f + .22f * expf(-u * 6));
            return a * tmin(1.0f, u * 70) * (t < .22f ? smooth(.22f, .18f, t) : expf(-u * 3.4f));
        });
        Z();
        make(S_HOOT, 1.5f, [&](float t) { // steam through three pipes
            float e = tmin(1.0f, t * 14) * smooth(1.5f, 1.15f, t), f = (t < .45f || t > .56f ? 1.0f : .45f), b = 1 - .04f * expf(-t * 9);
            return ((S(466 * b, t) + S(587 * b, t) * .8f + S(740 * b, t) * .6f) * .5f + (n() - lp(a, .3f)) * .22f) * e * f;
        });
        make(S_CHORD, 2.2f, [&](float t) { // forearm on the low end
            static const float F[7] = { 65.4f, 69.3f, 98, 130.8f, 155.6f, 185, 277.2f };
            float s = 0;
            for (int k = 0; k < 7; k++) s += (S(F[k], t) + .5f * S(F[k] * 2.003f, t) * expf(-t * 2) + .3f * S(F[k] * 3.01f, t) * expf(-t * 4)) * expf(-t * (1.1f + k * .25f));
            return s * .3f * tmin(1.0f, t * 300) + n() * expf(-t * 90) * .3f;
        });
        make(S_KEY, .7f, [&](float t) { return (S(392, t) + .45f * S(785, t) * expf(-t * 5) + .22f * S(1181, t) * expf(-t * 9)) * expf(-t * 5) * tmin(1.0f, t * 400) + n() * expf(-t * 160) * .2f; });
        Z();
        make(S_SPRAY, 1.7f, [&](float t) { return (n() - lp(a, .35f)) * (.75f + .25f * S(17 + 6 * t, t)) * tmin(1.0f, t * 16) * smooth(1.7f, 1.4f, t); });
        Z();
        make(S_POUR, .8f, [&](float t) { return (lp(a, .25f) * .8f + S(420 + 520 * t + 60 * S(23, t), t) * .35f * (S(11, t) > -.2f ? 1 : .3f)) * sinf(PI * t / .8f); });
    }
    static DWORD WINAPI thread(LPVOID p) {
        ((Audio*)p)->run();
        return 0;
    }
    void run() {
        while (!quit) {
            WaitForSingleObject(ev, 50);
            for (int i = 0; i < BUFS && !quit; i++)
                if (hdr[i].dwFlags & WHDR_DONE) {
                    mixInto(buf[i]);
                    hdr[i].dwFlags &= ~WHDR_DONE;
                    waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR));
                }
        }
    }
    void mixInto(short* o) {
        static float m[N * 2];
        float sp = speed, mv = musicVol * .85f, ra = rain, ni = night;
        for (int i = 0; i < N; i++) {
            float x = n();
            sm += (sp - sm) * .0006f;
            gust += (n() * .5f + .5f - gust) * .00006f;
            float f = .006f + .010f * gust + .045f * sm;
            w1 += (x - w1) * f;
            w2 += (w1 - w2) * tmin(.9f, f * 1.7f);
            float wind = w2 * .8f;
            rn += (x - rn) * .4f;
            float wet = (x - rn) * .035f * ra;
            // crickets, until it gets loud
            crT += 1.0f / RATE;
            float cq = fmodf(crT, 1.9f), pulse = cq < .5f ? tmax(0.0f, sinf(2 * PI * 21 * cq)) : 0, cr2 = sinf(2 * PI * fmodf(crT * 4150, 1.0f)) * pulse * .010f * ni * (1 - ra);
            if (crT > 190) crT -= 190;
            float ml = 0, mr = 0;
            if (mv > 0) band.render(ml, mr);
            m[i * 2] = wind * .9f + wet + cr2 + ml * mv;
            m[i * 2 + 1] = wind * .8f + wet + cr2 * .5f + mr * mv;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) {
            Voice& v = voices[k];
            const std::vector<float>& s = *v.s;
            bool done = false;
            for (int i = 0; i < N; i++) {
                size_t p = (size_t)v.pos;
                if (p + 1 >= s.size()) {
                    done = true;
                    break;
                }
                float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr;
                v.zl += (x - v.zl) * v.lp;
                m[i * 2] += v.zl * v.l;
                m[i * 2 + 1] += v.zl * v.r;
                v.pos += v.rate;
            }
            if (done) {
                voices[k] = voices.back();
                voices.pop_back();
            } else
                k++;
        }
        LeaveCriticalSection(&cs);
        float vol = volume;
        for (int i = 0; i < N * 2; i++) {
            float x = m[i] * vol;
            x = x / (1 + fabsf(x) * 0.6f) * 1.25f;
            o[i] = (short)(clampf(x, -1, 1) * 32000);
        }
    }
    void init() {
        quit = false;
        InitializeCriticalSection(&cs);
        synth();
        WAVEFORMATEX f = {};
        f.wFormatTag = WAVE_FORMAT_PCM;
        f.nChannels = 2;
        f.nSamplesPerSec = RATE;
        f.wBitsPerSample = 16;
        f.nBlockAlign = 4;
        f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
            LOG("audio: no output device, running silent");
            return;
        }
        memset(hdr, 0, sizeof hdr);
        for (int i = 0; i < BUFS; i++) {
            hdr[i].lpData = (LPSTR)buf[i];
            hdr[i].dwBufferLength = N * 4;
            memset(buf[i], 0, sizeof buf[i]);
            waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR));
            waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR));
        }
        ok = true;
        th = CreateThread(0, 0, thread, this, 0, 0);
        SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
        LOG("audio: on");
    }
    void shutdown() {
        if (!ok) return;
        quit = true;
        SetEvent(ev);
        WaitForSingleObject(th, 1000);
        waveOutReset(dev);
        for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR));
        waveOutClose(dev);
        ok = false;
    }
    void add(int id, float l, float rr, float lp, float rate) {
        if (!ok) return;
        EnterCriticalSection(&cs);
        int same = 0, fresh = 0;
        for (const Voice& v : voices)
            if (v.id == id) same++, fresh += v.pos < 900;
        if (voices.size() < 56 && same < 7 && fresh < 2) voices.push_back({ &snd[id], 0, rate, l, rr, lp, 0, id }); // forty things hit at once should not be forty times as loud
        LeaveCriticalSection(&cs);
    }
    void ui(int id, float g, float rate = 1) { add(id, g, g, 1, rate); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) {
        float d = len(rel), g = gain * 9 / (9 + d);
        if (g < 0.006f || d > 90) return;
        float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.75f : 0;
        add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1.0f + d * 0.018f), 0.06f, 1), rate);
    }
};

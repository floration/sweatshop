// audio.h - every sound is made at startup from sines and noise and mixed by hand into waveOut. The band (band.h) plays from the same tin.
#pragma once
#include <stddef.h>
#include "band.h"
#include <windows.h>
#include <mmsystem.h>

// The street the sound is in: eight delay lines that feed each other, and two walls that answer.
struct Street {
    static const int MASK = 32767;
    float d[8][8192] = {}, z[8] = {}, pre[MASK + 1] = {}, tapL = 3000, tapR = 4000, sl = 0, sr = 0;
    int at = 0;
    void run(float x, float size, float wallL, float wallR, float& l, float& r) { // size: 0 an open field, 1 a narrow alley. walls: samples there and back
        static const int LEN[8] = { 1423, 1907, 2473, 3109, 3881, 4637, 5701, 6947 };
        pre[at & MASK] = x;
        tapL += (wallL - tapL) * .00004f, tapR += (wallR - tapR) * .00004f;
        auto tap = [&](float back) {
            int i = (int)back;
            float f = back - i, a = pre[(at - i) & MASK], b = pre[(at - i - 1) & MASK];
            return a + (b - a) * f;
        };
        sl += (tap(tapL) - sl) * .32f, sr += (tap(tapR) - sr) * .32f; // plaster keeps the top
        float in = pre[(at - 700) & MASK], y[8], sum = 0;
        const float g = .70f + .15f * size;
        for (int i = 0; i < 8; i++) {
            float q = d[i][(at - LEN[i]) & 8191];
            z[i] += (q - z[i]) * .42f;
            y[i] = z[i], sum += z[i];
        }
        sum *= .25f;
        for (int i = 0; i < 8; i++) d[i][at & 8191] = (y[i] - sum) * g + in * (i & 1 ? -.35f : .35f) + 1e-18f;
        at++;
        const float slap = .22f + .40f * size;
        l = (y[0] + y[2] - y[4] + y[6]) * .42f + sl * slap + sr * slap * .25f;
        r = (y[1] - y[3] + y[5] + y[7]) * .42f + sr * slap + sl * slap * .25f;
    }
};

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5, TAKES = 4, VOICES = 72, LOOK = 128;
    struct Voice {
        const std::vector<float>* s;
        double pos, rate;
        float l, r, kl, kr, zl, zr; // how loud and how dull it is in each ear
        float dl, dr, wet;          // how much later it gets there, and how much of it goes round the houses
        int id;
        float loud() const { return tmax(l, r) * (s->size() ? tmax(.05f, 1 - (float)(pos / s->size())) : 0); }
    };
    std::vector<float> snd[S_COUNT][TAKES]; // nothing is ever hit twice in quite the same way
    volatile LONG takes = 0;                // how many of them are ready: the first before the game starts, the others while the title is up
    int take = 0, lastTake[S_COUNT] = {};
    float det = 1;
    std::vector<Voice> voices;
    Street street;
    volatile float space = .4f, wallL = 3000, wallR = 4000, bend = 1; // bend: how fast time goes
    float bendNow = 1, duck = 0, gain = 1, held = 1, look[LOOK][2] = {}, hpL = 0, hpR = 0;
    int holdT = 0, lookAt = 0;
    // for the tests
    float statPeak = 0, statGain = 1;
    double statBand = 0, statSfx = 0;
    int statVoices = 0, statStolen = 0;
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
        static const float DET[TAKES] = { 1, .965f, 1.04f, .985f };
        const bool song = id == S_LEVEL || id == S_PICK || id == S_CHEST || id == S_EVOLVE || id == S_JINGLE || id == S_COIN || id == S_KEY || id == S_HORN || id == S_GONG; // these stay in tune
        det = song ? 1 : DET[take];
        std::vector<float>& o = snd[id][take];
        o.resize((size_t)(secs * RATE));
        size_t m = o.size();
        float pk = 1e-6f;
        for (size_t i = 0; i < m; i++) {
            o[i] = f(i / (float)RATE);
            pk = tmax(pk, fabsf(o[i]));
        }
        for (size_t i = 0; i < m; i++) o[i] *= tmin(1.0f, (m - i) / 400.0f) / pk;
    }
    void synth(int which) {
        take = which;
        float a = 0, b = 0, c = 0;
        auto S = [&](float f, float t) { return sinf(2 * PI * f * det * t); };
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

        // ---- what they are made of. Pieces: a handful of the same thing landing, sooner and sooner
        auto bits = [&](float t, int k, float first, float gap, float f0, float ring) {
            float s = 0, at = first;
            for (int i = 0; i < k; i++) {
                float u = t - at;
                if (u < 0) break;
                float f = f0 * (1 + .45f * ((hash2(i, take, 77) & 255) / 255.0f - .3f));
                if (u * ring < 9) s += (S(f, u) + .6f * S(f * 1.83f, u) + (u < .0015f ? n() : 0)) * expf(-u * ring) * (1 - .10f * i);
                at += gap * (.6f + .8f * ((hash2(i, take, 78) & 255) / 255.0f));
                gap *= .84f;
            }
            return s;
        };
        auto hum = [&](float f, float t) { return 2 * fmodf(t * f * det, 1.0f) - 1; }; // a saw
        make(S_HIT_BONE, .10f, [&](float t) { return (S(1480, t) + .7f * S(2330, t) + .4f * S(3710, t)) * expf(-t * 85) + n() * expf(-t * 240) * .7f + S(420, t) * expf(-t * 70) * .6f; });
        make(S_HIT_METAL, .22f, [&](float t) { return (S(610, t) + .8f * S(1587, t) + .6f * S(2713, t) + .35f * S(4120, t)) * expf(-t * 26) * .7f + n() * expf(-t * 190) + S(180, t) * expf(-t * 60); });
        Z();
        make(S_HIT_SOFT, .14f, [&](float t) { return lp(a, .11f) * 3.2f * expf(-t * 42) + S(155 - 420 * t, t) * expf(-t * 36); });
        make(S_HIT_WOOD, .14f, [&](float t) { return S(395, t) * expf(-t * 52) + .6f * S(872, t) * expf(-t * 78) + .3f * S(1710, t) * expf(-t * 120) + n() * expf(-t * 170) * .6f; });
        make(S_HIT_CHINA, .16f, [&](float t) { return (S(2650, t) + .7f * S(4180, t) + .4f * S(5920, t)) * expf(-t * 38) * .8f + n() * expf(-t * 210) * .7f + S(700, t) * expf(-t * 90) * .4f; });
        Z();
        make(S_KILL_BONE, .55f, [&](float t) { return n() * expf(-t * 60) * .7f + S(230 - 260 * t, t) * expf(-t * 22) + bits(t, 9, .035f, .070f, 1650, 90) * .55f; });
        make(S_KILL_METAL, .80f, [&](float t) { return n() * expf(-t * 48) * .8f + (S(233, t) + .8f * S(611, t) + .6f * S(1370, t) + .4f * S(2290, t)) * expf(-t * 9) * .45f + S(90, t) * expf(-t * 24) + S(300 + 60 * S(14 - 8 * t, t), t) * expf(-t * 7) * .22f + bits(t, 6, .10f, .11f, 2900, 38) * .30f; });
        Z();
        make(S_KILL_SOFT, .50f, [&](float t) { return S(120 + 240 * expf(-t * 45), t) * expf(-t * 20) * 1.3f + lp(a, .16f) * 2.2f * expf(-t * 11) + (t > .05f ? S(760 - 900 * (t - .05f), t) * expf(-(t - .05f) * 15) * .28f : 0); });
        make(S_KILL_WOOD, .65f, [&](float t) { return (n() * (S(61, t) > .2f ? 1 : .25f)) * expf(-t * 32) + S(170, t) * expf(-t * 26) * 1.1f + bits(t, 8, .05f, .085f, 520, 62) * .55f; });
        make(S_KILL_CHINA, .75f, [&](float t) { return n() * expf(-t * 42) * .8f + (S(2350, t) + .7f * S(3720, t) + .5f * S(5210, t)) * expf(-t * 15) * .35f + bits(t, 12, .03f, .075f, 3900, 46) * .42f; });

        // ---- what they sound like on their way over
        make(S_CHATTER, .26f, [&](float t) { return bits(t, 4, .002f, .075f, 1250, 105) + bits(t, 4, .014f, .075f, 800, 120) * .6f; });
        Z();
        make(S_FLAP, .26f, [&](float t) {
            float u = fmodf(t, .13f) / .13f, e = u < .45f ? sinf(PI * u / .45f) : 0;
            return (lp(a, .22f) * 1.8f + (n() - a) * .10f) * e * e * (t < .13f ? 1 : .7f);
        });
        make(S_CLACK, .22f, [&](float t) { return bits(t, 2, .001f, .10f, 560, 70); });
        Z();
        make(S_RATTLE, .62f, [&](float t) { return ((S(2310, t) + .8f * S(3470, t) + .7f * S(1240, t)) * .4f + (n() - lp(a, .4f)) * .5f) * powf(fabsf(S(11.3f, t)) * fabsf(S(17.1f, t)), 1.5f) * sinf(PI * t / .62f); });
        Z();
        make(S_HUM, .95f, [&](float t) {
            a += (hum(119, t) + .6f * hum(120.4f, t) - a) * .16f;
            return (a + .25f * S(1190, t) * (S(120, t) > .7f ? 1 : 0)) * powf(sinf(PI * t / .95f), .7f) * (n() > -.98f ? 1 : .3f);
        });
        Z();
        make(S_SLOSH, .85f, [&](float t) { return (lp(a, .05f + .05f * S(2.6f, t)) * 3 + S(210 + 130 * S(5.3f, t), t) * .28f * tmax(0.0f, S(7.7f, t))) * sinf(PI * t / .85f); });
        Z();
        make(S_MOTOR, .95f, [&](float t) {
            a += (hum(63 + 3 * S(3, t), t) + .5f * hum(127, t) + n() * .5f - a) * .20f;
            return a * powf(sinf(PI * t / .95f), .6f) * (1 + .25f * S(17, t));
        });
        Z();
        make(S_SCRAPE, .60f, [&](float t) {
            lp(a, .30f), b += (a - b) * .07f;
            return (a - b) * (.35f + .65f * powf(fabsf(S(23 + 9 * t, t)), 3)) * sinf(PI * t / .6f) * 2 + S(96, t) * .35f * sinf(PI * t / .6f) * fabsf(S(23, t));
        });
        make(S_CREAK, .90f, [&](float t) { // sticks, slips, sticks
            float f = 34 + 46 * t / .9f + 9 * S(2.3f, t), u = fmodf(t * f, 1.0f) / f;
            return (S(640, u) + .7f * S(1130, u) + .4f * S(2210, u)) * expf(-u * 190) * sinf(PI * t / .9f);
        });
        Z();
        make(S_HISS, .80f, [&](float t) { return (n() - lp(a, .38f)) * powf(sinf(PI * t / .8f), 1.6f) * (.85f + .15f * S(31, t)); });
        make(S_CHINK, .36f, [&](float t) { return bits(t, 3, .001f, .085f, 3350, 34); });
        make(S_SQUEAK, .46f, [&](float t) { return (S(870 + 260 * S(2.1f, t), t) + .4f * S(1760 + 500 * S(2.1f, t), t)) * (.5f + .5f * S(41, t)) * sinf(PI * t / .46f); });
        make(S_CLANK, .34f, [&](float t) { return bits(t, 2, .001f, .13f, 1180, 24) + .4f * bits(t, 2, .001f, .13f, 2710, 40); });
        Z();
        make(S_CHUFF, .34f, [&](float t) { return lp(a, .32f * expf(-t * 7) + .03f) * 2 * expf(-t * 10) * tmin(1.0f, t * 60) + S(74, t) * expf(-t * 17) * .8f; });
        make(S_TICK, .07f, [&](float t) { return (S(2100, t) + .7f * S(3390, t)) * expf(-t * 130) + n() * expf(-t * 400) * .5f + S(610, t) * expf(-t * 110) * .5f; });

        // ---- me and the town
        make(S_HEART, .55f, [&](float t) {
            float u = t - .20f;
            return S(47 + 26 * expf(-t * 40), t) * expf(-t * 17) * tmin(1.0f, t * 120) + (u > 0 ? .75f * S(42 + 22 * expf(-u * 40), u) * expf(-u * 15) * tmin(1.0f, u * 120) : 0);
        });
        Z();
        make(S_GRUDGE, 2.6f, [&](float t) { // a whole street clearing its throat
            float e = tmin(1.0f, t * 2.2f) * smooth(2.6f, 1.5f, t), f = 1 - .10f * t / 2.6f;
            float x = hum(49 * f, t) + hum(51.7f * f, t) + .8f * hum(73.4f * f, t) + .5f * hum(103.8f * f, t) + n() * .5f;
            a += (x - a) * (.02f + .12f * e);
            b += (a - b) * .5f;
            return b * e * (.7f + .3f * S(21, t)) + S(38, t) * expf(-t * 2.5f) * 1.2f;
        });
        Z();
        make(S_STEP_GRASS, .15f, [&](float t) { return (n() - lp(a, .5f)) * .5f * expf(-t * 34) * (S(70, t) > -.3f ? 1 : .3f) + a * .8f * expf(-t * 40); });
        Z();
        make(S_STEP_ROOF, .15f, [&](float t) { return S(208, t) * expf(-t * 55) * .8f + S(96, t) * expf(-t * 45) * .7f + lp(a, .30f) * expf(-t * 60); });
        Z();
        make(S_DOG, .95f, [&](float t) { // two houses down
            float u = t < .42f ? t : t - .42f, e = tmin(1.0f, u * 70) * expf(-u * 15), f = 330 + 260 * expf(-u * 26) - 240 * u;
            a += (hum(f, u) + n() * .6f - a) * .24f;
            b += (a - b) * .03f;
            return (a - b) * e;
        });
        make(S_OWL, 2.0f, [&](float t) {
            auto hoo = [&](float at, float L) {
                float u = t - at;
                return u > 0 && u < L ? (S(372 - 26 * u, u) + .12f * S(744 - 52 * u, u)) * powf(sinf(PI * u / L), .8f) : 0.0f;
            };
            return hoo(0, .42f) + .6f * hoo(.72f, .16f) + hoo(.95f, .20f) + hoo(1.25f, .60f);
        });
        make(S_BIRD, .90f, [&](float t) {
            float u = fmodf(t, .18f), k = floorf(t / .18f);
            return u < .11f ? S(3000 + 260 * k + 2600 * u, u) * sinf(PI * u / .11f) * (1 - .12f * k) : 0.0f;
        });
        InterlockedExchange(&takes, which + 1);
    }
    static DWORD WINAPI more(LPVOID p) { // the other takes
        for (int i = 1; i < TAKES; i++) {
            if (((Audio*)p)->quit) break;
            ((Audio*)p)->synth(i);
        }
        return 0;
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
        static float m[N * 2], fx[N * 2], send[N];
        const float sp = speed, mv = musicVol * .85f, ra = rain, ni = night, size = space, wl = wallL, wr = wallR;
        memset(fx, 0, sizeof fx);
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
            ml *= mv, mr *= mv;
            m[i * 2] = ml, m[i * 2 + 1] = mr;
            send[i] = (ml + mr) * .06f;
            fx[i * 2] = wind * .9f + wet + cr2;
            fx[i * 2 + 1] = wind * .8f + wet + cr2 * .5f;
        }
        EnterCriticalSection(&cs);
        statVoices = tmax(statVoices, (int)voices.size());
        const float bendWas = bendNow;
        bendNow += (bend - bendNow) * .08f;
        for (size_t k = 0; k < voices.size();) {
            Voice& v = voices[k];
            const std::vector<float>& s = *v.s;
            const double end = (double)s.size() - 1;
            auto ear = [&](double p) {
                if (p < 0 || p >= end) return 0.0f;
                size_t q = (size_t)p;
                return s[q] + (s[q + 1] - s[q]) * (float)(p - q);
            };
            const float late = tmax(v.dl, v.dr);
            for (int i = 0; i < N; i++) {
                float x = ear(v.pos - v.dl), y = v.dl == v.dr ? x : ear(v.pos - v.dr);
                v.zl += (x - v.zl) * v.kl;
                v.zr += (y - v.zr) * v.kr;
                fx[i * 2] += v.zl * v.l;
                fx[i * 2 + 1] += v.zr * v.r;
                send[i] += (v.zl * v.l + v.zr * v.r) * v.wet;
                v.pos += v.rate * (bendWas + (bendNow - bendWas) * i / N);
            }
            if (v.pos - late >= end) {
                voices[k] = voices.back();
                voices.pop_back();
            } else
                k++;
        }
        LeaveCriticalSection(&cs);
        const float vol = volume;
        for (int i = 0; i < N; i++) {
            float wl_, wr_;
            street.run(send[i], size, wl, wr, wl_, wr_);
            float l = fx[i * 2] + wl_, rr = fx[i * 2 + 1] + wr_;
            // the band steps back when something big happens
            float e = tmax(fabsf(l), fabsf(rr));
            duck += (e - duck) * (e > duck ? .004f : .00006f);
            const float back = 1 / (1 + 1.3f * tmax(0.0f, duck - .12f));
            statBand += (double)m[i * 2] * m[i * 2] * back * back, statSfx += (double)l * l;
            l += m[i * 2] * back, rr += m[i * 2 + 1] * back;
            // nothing below what a speaker can do
            hpL += (l - hpL) * .0036f, hpR += (rr - hpR) * .0036f;
            l = (l - hpL) * vol * 1.25f, rr = (rr - hpR) * vol * 1.25f;
            // and never over the edge: look a moment ahead and turn it down before it gets there
            float pk = tmax(fabsf(l), fabsf(rr)), need = pk > .94f ? .94f / pk : 1;
            statPeak = tmax(statPeak, pk);
            if (need <= held)
                held = need, holdT = LOOK;
            else if (holdT-- <= 0)
                held += (need - held) * .0002f;
            gain += (held - gain) * (held < gain ? .05f : .01f);
            statGain = tmin(statGain, gain);
            float* q = look[lookAt];
            float ol = q[0] * gain, or_ = q[1] * gain;
            q[0] = l, q[1] = rr;
            lookAt = (lookAt + 1) % LOOK;
            o[i * 2] = (short)(clampf(ol, -1, 1) * 32000);
            o[i * 2 + 1] = (short)(clampf(or_, -1, 1) * 32000);
        }
    }
    void quiet() { // the same thing without anybody hearing it
        quit = false;
        InitializeCriticalSection(&cs);
        for (int i = 0; i < TAKES; i++) synth(i);
        ok = true;
    }
    HANDLE rest = 0;
    void init() {
        quit = false;
        InitializeCriticalSection(&cs);
        LARGE_INTEGER fq, t0, t1;
        QueryPerformanceFrequency(&fq);
        QueryPerformanceCounter(&t0);
        synth(0);
        QueryPerformanceCounter(&t1);
        LOG("audio: %d sounds in %.0f ms", S_COUNT, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart);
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
        rest = CreateThread(0, 0, more, this, 0, 0);
        if (rest) SetThreadPriority(rest, THREAD_PRIORITY_BELOW_NORMAL);
        LOG("audio: on");
    }
    void shutdown() {
        if (!ok) return;
        quit = true;
        if (rest) WaitForSingleObject(rest, 5000), CloseHandle(rest), rest = 0;
        SetEvent(ev);
        WaitForSingleObject(th, 1000);
        waveOutReset(dev);
        for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR));
        waveOutClose(dev);
        ok = false;
    }
    void add(Voice v) {
        if (!ok) return;
        EnterCriticalSection(&cs);
        int same = 0, fresh = 0, weak = -1;
        for (size_t i = 0; i < voices.size(); i++) {
            const Voice& q = voices[i];
            if (q.id == v.id) same++, fresh += q.pos < 900;
            if (weak < 0 || q.loud() < voices[weak].loud()) weak = (int)i;
        }
        if (same < 7 && fresh < 2) { // forty things hit at once should not be forty times as loud
            const int have = tmax(1, (int)takes);
            int k = have > 1 ? (lastTake[v.id] + 1 + (int)(rnd01(pickR) * (have - 1))) % have : 0; // never the same one twice in a row
            lastTake[v.id] = k;
            v.s = &snd[v.id][k];
            if ((int)voices.size() < VOICES)
                voices.push_back(v);
            else if (voices[weak].loud() < tmax(v.l, v.r))
                voices[weak] = v, statStolen++; // nobody misses the quietest one
        }
        LeaveCriticalSection(&cs);
    }
    u32 pickR = 777;
    void ui(int id, float g, float rate = 1, float wet = 0) { add({ 0, 0, rate, g, g, 1, 1, 0, 0, 0, 0, wet, id }); }
    // rel: where it is from here. right, ahead: how my head is turned. walls: 1 if there is a house in between
    void at(int id, vec3 rel, vec3 right, vec3 ahead, float gain, float rate = 1, float walls = 0) {
        float d = len(rel), g = gain * 9 / (9 + d) * (1 - .45f * walls);
        if (g < 0.006f || d > 90) return;
        float side = d > .3f ? clampf(dot(rel, right) / d, -1, 1) : 0, front = d > .3f ? dot(rel, ahead) / d : 1, pan = side * .72f;
        float k = clampf(1.0f / (1.0f + d * .018f), .06f, 1) * (1 - .62f * walls) * (1 - .38f * tmax(0.0f, -front)); // the back of an ear is made of ear
        Voice v = {};
        v.rate = rate, v.id = id;
        v.l = g * sqrtf(.5f * (1 - pan)) * 1.4f, v.r = g * sqrtf(.5f * (1 + pan)) * 1.4f;
        v.kl = k * (1 - .55f * tmax(0.0f, side)), v.kr = k * (1 - .55f * tmax(0.0f, -side));
        v.dl = 28 * tmax(0.0f, side) * rate, v.dr = 28 * tmax(0.0f, -side) * rate; // two thirds of a millisecond round the head
        v.wet = clampf(.16f + d * .016f + .25f * walls, 0, .9f);
        add(v);
    }
};

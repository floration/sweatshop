// audio.h - every sound is worked out at startup and mixed by hand into waveOut. A shot is built the way a real one is heard: a snap, a crack, a thump,
// the action working, then its echo off the hills. Most sounds exist in three takes, so nothing repeats exactly. The music is made up while it plays.
#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <functional>
#include <initializer_list>
#include "game.h"

struct Filter { // one filter with three outputs: below, around and above a frequency
    float a = 0, b = 0, lo = 0, ba = 0, hi = 0;
    void go(float x, float f, float q = .7f) {
        const float g = tanf(PI * clampf(f, 10, 18000) / 44100), k = 1 / q, h = 1 / (1 + g * (g + k));
        hi = (x - (g + k) * a - b) * h;
        ba = g * hi + a, a = g * hi + ba, lo = g * ba + b, b = g * ba + lo;
    }
};

struct Band {
    static const int RATE = 44100;
    volatile float want = 0, muffle = 0; // 0 peace, 1 war
    float heat = 0, mf = 0, lpL = 0, lpR = 0;
    u32 r = 777;
    int step = 0, bar = 0, left = 0, root = 0;
    struct Note {
        int kind; // 0 strings, 1 plucked low string, 2 horn, 3 drum, 4 snare, 5 shaker, 6 bass
        float f, t, len, v, pan, a, b, c, d;
    };
    std::vector<Note> n;
    std::vector<float> echo = std::vector<float>(RATE * 2, 0.0f);
    int ep = 0;
    float R() { return rnd01(r); }
    static float hz(int k) { return 55.0f * powf(2, k / 12.0f); }
    void add(int kind, float f, float len, float v, float pan) {
        if (n.size() < 48) n.push_back({ kind, f, 0, len, v, pan, 0, R(), 0, 0 });
    }
    int at = 4;
    void tick() { // twelve to a bar, in two slow heaves of six
        static const int CH[8] = { 0, 0, 5, 0, -2, -2, 3, -5 }; // dorian, mostly bare fifths
        static const int SC[7] = { 0, 2, 3, 5, 7, 9, 10 };
        const float h = heat;
        const int c = root + CH[bar % 8];
        const float beat = 60.0f / 66 / 6 * (1.0f - .12f * h);
        if (step == 0 && bar % 24 == 0) root = (int)(R() * 5) - 1;
        if (step == 0) {
            const float l = beat * 12 + .7f;
            add(0, hz(root), l, .10f, -.3f), add(0, hz(c + 19), l, .070f, .4f), add(0, hz(c + 12), l, .08f, 0);
            if (h > .3f) add(0, hz(c + 24), l, .040f, .2f);
        }
        if (step % 3 == 0 && (h > .2f || step == 0)) add(1, hz(c + (step == 9 ? 7 : 0)), .5f, .07f + .08f * h, step % 6 ? .3f : -.3f);
        // a tune that wanders by steps and rests on the heaves
        if ((step == 0 || step == 6) && bar % 4 != 3 && R() < (h < .4f ? .5f : .3f)) {
            at += (int)(R() * 5) - 2;
            at = at < 0 ? 1 : at > 11 ? 9 : at;
            add(2, hz(root + 12 + SC[at % 7] + 12 * (at / 7)), beat * 7, .085f, R() * .6f - .3f);
        }
        if (h > .25f) {
            if (step == 0 || step == 6 || (h > .6f && (step == 4 || step == 10))) add(3, 0, .9f, .55f * h + .15f, 0);
            if (step == 6 || (h > .75f && step == 11)) add(4, 0, .30f, .20f * h, .1f);
            if (h > .5f) add(5, 0, .09f, (step % 3 ? .02f : .045f) * h, .35f);
            if (step % 6 == 0 || step % 6 == 2 || step % 6 == 3 || step % 6 == 5) add(6, hz(c - 12 + (step == 11 ? 7 : step == 5 ? 10 : 0)), .22f, .24f * h, 0);
        } else if (step == 0 || (step == 6 && bar % 2))
            add(3, 0, .9f, step ? .12f : .22f, 0);
        step = (step + 1) % 12;
        if (!step) bar++;
        left = (int)(beat * RATE);
    }
    void render(float& l, float& rr) {
        if (left-- <= 0) heat += clampf(want - heat, -.02f, .09f), tick();
        l = rr = 0;
        const float dt = 1.0f / RATE;
        for (size_t i = 0; i < n.size(); i++) {
            Note& q = n[i];
            const float t = q.t;
            float x = 0;
            switch (q.kind) {
            case 0: { // two saws a little apart, through a slow filter
                q.a += q.f * dt, q.b += q.f * 1.004f * dt;
                q.a -= floorf(q.a), q.b -= floorf(q.b);
                const float s = q.a + q.b - 1, e = tmin(1.0f, t / 1.4f) * tmin(1.0f, (q.len - t) / .8f), k = .022f + .045f * heat + .010f * sinf(t * .9f);
                q.c += (s - q.c) * k, q.d += (q.c - q.d) * (k * 2.5f);
                x = q.d * 1.15f * tmax(0.0f, e);
                break;
            }
            case 1: // struck with the thumb: bright for a moment, then round
                q.a += q.f * dt;
                q.a -= floorf(q.a);
                q.c += ((q.a * 2 - 1) - q.c) * (.015f + .14f * expf(-t * 30));
                x = q.c * expf(-t * 7) * tmin(1.0f, t * 400) * 1.3f;
                break;
            case 2: { // far away over the hills
                const float f = q.f * (1 + .003f * sinf(t * 27) * tmin(1.0f, t * 1.5f)), e = tmin(1.0f, t / .22f) * tmin(1.0f, tmax(0.0f, q.len - t) / .5f);
                q.a += f * dt;
                q.a -= floorf(q.a);
                q.c += ((q.a * 2 - 1) - q.c) * (.012f + .05f * e), q.d += (q.c - q.d) * (.02f + .07f * e);
                x = q.d * e * 1.6f;
                break;
            }
            case 3: { // a big skin drum: the stick, then the skin
                q.a += (46 + 70 * expf(-t * 30)) * dt;
                const float w = R() * 2 - 1;
                q.c += (w - q.c) * .09f;
                x = sinf(2 * PI * q.a) * expf(-t * 6) * 1.35f + q.c * expf(-t * 26) * 1.6f;
                break;
            }
            case 4: {
                const float w = R() * 2 - 1;
                q.c += (w - q.c) * .35f, q.d += (q.c - q.d) * .04f;
                x = (q.c - q.d) * expf(-t * 15) + .45f * sinf(2 * PI * 172 * t) * expf(-t * 24);
                break;
            }
            case 5: {
                const float w = R() * 2 - 1;
                q.c += (w - q.c) * .3f;
                x = (w - q.c) * sinf(PI * tmin(1.0f, t / q.len)) * .8f;
                break;
            }
            case 6:
                q.a += q.f * dt;
                q.a -= floorf(q.a);
                q.c += (q.a * 2 - 1 - q.c) * (.03f + .10f * expf(-t * 12));
                x = q.c * expf(-t * 6) * tmin(1.0f, t * 400);
                break;
            }
            q.t += dt;
            x *= q.v;
            l += x * (1 - tmax(0.0f, q.pan)), rr += x * (1 + tmin(0.0f, q.pan));
            if (q.t > q.len) n[i] = n.back(), n.pop_back(), i--;
        }
        const int D = (int)echo.size();
        const float e0 = echo[(ep + D - 21600) % D], e1 = echo[(ep + D - 28800) % D];
        echo[ep] = (l + rr) * .30f + (e0 + e1) * .22f;
        ep = (ep + 1) % D;
        l += e0 * .5f, rr += e1 * .5f;
        mf += (muffle - mf) * .0004f;
        const float k = lerpf(1, .06f, mf);
        lpL += (l - lpL) * k, lpR += (rr - lpR) * k;
        const float lv = lerpf(1.5f, .55f, clampf(heat * 2, 0, 1)); // war has far more notes at once
        l = lpL * lv, rr = lpR * lv;
    }
};

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 4, TAKES = 3, ROOM = 72, MINE_ROOM = 24; // so many voices for the war, and so many kept free for you
    struct Voice {
        const std::vector<float>* s;
        double pos, rate; // pos is below zero until the sound has traveled here
        float l, r, lp, zl, fade; // fade: how fast it is being taken away, 0 for not at all
        float vol;
        int id;
        bool own;
    };
    std::vector<float> snd[S_COUNT][TAKES];
    int takes[S_COUNT] = {}, last[S_COUNT] = {};
    std::vector<Voice> voices;
    CRITICAL_SECTION cs;
    HWAVEOUT dev;
    WAVEHDR hdr[BUFS];
    short buf[BUFS][N * 2];
    HANDLE ev, th;
    volatile bool quit;
    bool ok = false;
    volatile float volume = 1, musicVol = .5f, wind = .3f, rain = 0;
    float w1 = 0, w2 = 0, r1 = 0, r2 = 0, r3 = 0, drop = 0, pour = 0, gust = .4f, duck = 0, squeeze = 0;
    u32 r = 99991;
    Band band;

    // ---- the workshop
    struct Dice { // one sound's own noise, so all can be made at once
        u32 s;
        float n() { return rnd01(s) * 2 - 1; }
        float in(float a, float b) { return a + (b - a) * rnd01(s); }
    };
    static float S(float f, float t) { return sinf(2 * PI * f * t); }
    static float D(float t, float half) { return t < 0 ? 0 : expf(-t / half); } // dies away; `half` is the time to a third
    static void finish(std::vector<float>& o, float peak = .98f) { // even level, no click at either end
        const size_t m = o.size();
        float pk = 1e-6f, mean = 0;
        for (float x : o) mean += x / m;
        for (float& x : o) x -= mean, pk = tmax(pk, fabsf(x));
        for (size_t i = 0; i < m; i++) o[i] *= peak / pk * tmin(1.0f, (m - i) / 900.0f) * tmin(1.0f, (i + 1) / 12.0f);
        pk = 1e-6f;
        for (float x : o) pk = tmax(pk, fabsf(x));
        for (float& x : o) x *= peak / pk;
    }
    static void echoes(std::vector<float>& o, std::initializer_list<P2> at, float dull) { // x: seconds later, y: how loud; each one duller than the last
        std::vector<float> dry = o;
        float f = dull;
        for (P2 e : at) {
            Filter q;
            const size_t k = (size_t)(e.x * RATE);
            for (size_t i = k; i < o.size(); i++) q.go(dry[i - k], f), o[i] += q.lo * e.y;
            f *= .75f;
        }
    }
    struct Knock { // steel on steel: a few tones that do not fit together, and the scrape before them
        float at, f, ring, loud;
    };
    static void metal(std::vector<float>& o, Dice& d, std::initializer_list<Knock> list) {
        static const float RATIO[6] = { 1, 1.51f, 2.32f, 3.17f, 4.24f, 5.63f };
        for (const Knock& k : list) {
            float ph[6], am[6], fr[6];
            for (int j = 0; j < 6; j++) ph[j] = d.in(0, 1), am[j] = d.in(.4f, 1) / (1 + j * .35f), fr[j] = k.f * RATIO[j] * d.in(.96f, 1.04f);
            Filter a, b;
            const size_t from = (size_t)(k.at * RATE);
            for (size_t i = from; i < o.size(); i++) {
                const float t = (i - from) / (float)RATE;
                if (t > k.ring * 9 + .05f) break;
                float x = 0;
                for (int j = 0; j < 6; j++)
                    if (fr[j] < 15000) x += am[j] * S(fr[j], t + ph[j]) * D(t, k.ring / (1 + j * .5f));
                const float w = d.n();
                a.go(w, k.f * 2.2f, 1.2f), b.go(w, 240, .8f);
                o[i] += k.loud * (x * .30f + a.ba * D(t, .004f) * 1.5f + b.lo * D(t, .016f) * 2.2f + w * D(t, .0012f) * .5f);
            }
        }
    }
    struct Shot_ { // what a gun sounds like
        float snap, crack, bright, crackT; // the first millisecond; the hiss of the blast, its pitch and length
        float body, bodyT, thump, hi, lo, thumpT; // the boom; the push in the chest falls from hi to lo
        float mech, mechAt, tail, tailT, drive, len;
    };
    static void shot(std::vector<float>& o, Dice& d, const Shot_& g) {
        o.assign((size_t)(g.len * RATE), 0.0f);
        Filter a, b, c, e, h, p;
        float ph = 0;
        const float tone = d.in(.94f, 1.06f);
        for (size_t i = 0; i < o.size(); i++) {
            const float t = i / (float)RATE, w = d.n(), w2 = d.n();
            h.go(w, 4200), a.go(w, g.bright * tone * (.35f + .65f * D(t, .020f)), .9f), b.go(w2, 220 + g.bright * 1.1f * D(t, g.bodyT * .35f), .8f);
            ph += (g.lo + (g.hi - g.lo) * D(t, .022f)) * tone / RATE;
            float x = h.hi * D(t, .0011f) * g.snap * 1.6f + a.ba * D(t, g.crackT) * g.crack * 1.8f + b.lo * D(t, g.bodyT) * g.body * 2.4f + sinf(2 * PI * ph) * D(t, g.thumpT) * tmin(1.0f, t * 900) * g.thump;
            x = tanhf(x * g.drive); // too loud for any microphone: that is what makes it sound loud
            c.go(w2, 240 + 1500 * D(t, .10f), .6f), e.go(c.lo, 90, .6f);
            p.go(w2, 2400, .7f); // the bite on top: without it every gun sounds as if it stood behind a wall
            o[i] = tanhf((x * .85f + p.hi * g.crack * g.snap * (.85f * D(t, g.crackT * .9f) + .18f * D(t, g.crackT * 3))) * 1.8f) + e.hi * g.tail * smooth(0, .012f, t) * D(t, g.tailT) * 2.0f;
        }
        metal(o, d, { { g.mechAt, 1900, .012f, g.mech * .5f }, { g.mechAt + .022f, 2600, .010f, g.mech * .4f } });
        echoes(o, { { .085f, .16f * g.tail + .03f }, { .170f, .13f * g.tail + .02f }, { .290f, .10f * g.tail } }, 1500);
    }
    static void blast(std::vector<float>& o, Dice& d, float len, float lo, float bodyT, float tailT, float rubble) {
        o.assign((size_t)(len * RATE), 0.0f);
        Filter a, b, c, e, f;
        float ph = 0, grit = 0;
        for (size_t i = 0; i < o.size(); i++) {
            const float t = i / (float)RATE, w = d.n(), w2 = d.n();
            a.go(w, 2600 * D(t, .05f) + 300, .8f), b.go(w2, 90 + 900 * D(t, bodyT * .4f), .9f), c.go(w, 130 + 380 * D(t, .5f), .7f);
            ph += (lo + lo * 2.4f * D(t, .05f)) / RATE;
            float x = w * D(t, .002f) + a.ba * D(t, .045f) * 1.7f + b.lo * D(t, bodyT) * 3.4f + sinf(2 * PI * ph) * D(t, bodyT * 1.3f) * 1.3f;
            x = tanhf(x * 2.1f);
            if (rnd01(d.s) > .9988f) grit = d.in(.3f, 1); // stones come down again
            f.go(w2 * grit, 1500, 1.4f), grit *= .985f, e.go(c.lo, 45, .6f);
            o[i] = x + e.hi * D(t, tailT) * smooth(0, .05f, t) * 2.6f + f.ba * rubble * smooth(.12f, .35f, t) * D(t - .3f, tailT * .7f) * (t > .12f ? 1 : 0);
        }
        echoes(o, { { .13f, .22f }, { .27f, .17f }, { .46f, .12f } }, 800);
    }
    static float horn(float f, float t, float len, float bright) { // brass, without the shine: every tone comes in a little later than the one below
        float x = 0;
        const float e = smooth(0, .07f, t) * smooth(len, len - .25f, t);
        for (int k = 1; k < 9; k++) x += (S(f * k, t) + S(f * k * 1.0035f, t + .3f)) / (k * (1 + k * (1.1f - bright))) * smooth(k * .010f, k * .010f + .08f, t);
        return x * e * .5f;
    }
    void synth() {
        struct Job {
            int id, take;
            std::function<void(std::vector<float>&, Dice&)> f;
        };
        std::vector<Job> jobs;
        auto make = [&](int id, int n, std::function<void(std::vector<float>&, Dice&)> f) {
            takes[id] = n;
            for (int k = 0; k < n; k++) jobs.push_back({ id, k, f });
        };
        auto wave = [&](int id, int n, float len, auto f) { // f(t, dice, three filters)
            make(id, n, [=](std::vector<float>& o, Dice& d) {
                Filter q[3];
                o.resize((size_t)(len * RATE));
                for (size_t i = 0; i < o.size(); i++) o[i] = f(i / (float)RATE, d, q);
            });
        };
        // guns.      snap crack bright crackT  body bodyT thump hi  lo  thumpT mech at    tail tailT drive len
        const struct { int id; Shot_ g; } GUNSHOT[] = {
            { S_R0, { 1.0f, .85f, 2100, .018f, 1.10f, .060f, 1.25f, 190, 62, .070f, .30f, .046f, .34f, .20f, 2.2f, .70f } },    // the Maul: heavy and square
            { S_R1, { 1.1f, 1.00f, 3000, .013f, .80f, .040f, .85f, 230, 84, .045f, .38f, .034f, .26f, .15f, 2.0f, .55f } },     // the Thresher: dry, fast
            { S_R2, { 1.3f, 1.15f, 3900, .015f, .70f, .044f, .95f, 260, 76, .055f, .24f, .040f, .32f, .19f, 2.0f, .62f } },     // the Lancet: a clean crack
            { S_SMG, { .9f, .95f, 2700, .010f, .75f, .030f, .60f, 250, 105, .032f, .48f, .028f, .18f, .11f, 1.9f, .42f } },
            { S_DMR, { 1.4f, 1.20f, 2700, .024f, 1.25f, .085f, 1.30f, 210, 56, .085f, .34f, .060f, .55f, .34f, 2.5f, 1.10f } },
            { S_LONG, { 1.6f, 1.40f, 2300, .034f, 1.60f, .130f, 1.60f, 190, 44, .130f, .10f, .070f, .85f, .62f, 3.0f, 2.00f } },
            { S_HEAVY, { .9f, .90f, 1700, .020f, 1.30f, .066f, 1.40f, 170, 58, .070f, .52f, .038f, .36f, .20f, 2.4f, .66f } },
            { S_SCATTER, { 1.1f, 1.10f, 1500, .034f, 1.70f, .120f, 1.60f, 150, 46, .120f, .10f, .060f, .62f, .40f, 3.0f, 1.30f } },
            { S_PISTOL, { 1.1f, .95f, 2500, .013f, .90f, .044f, .90f, 260, 88, .046f, .40f, .036f, .26f, .17f, 2.0f, .52f } },
            { S_SUPP, { .20f, .50f, 1100, .022f, .55f, .034f, .40f, 170, 80, .036f, .80f, .026f, .05f, .08f, 1.2f, .34f } },     // you hear the action more than the shot
            { S_AUTO, { .9f, .90f, 1500, .024f, 1.40f, .080f, 1.50f, 150, 50, .085f, .20f, .044f, .45f, .26f, 2.5f, .80f } },
            { S_CANNON, { 1.3f, 1.30f, 1200, .060f, 2.20f, .260f, 2.20f, 130, 32, .280f, .06f, .30f, 1.00f, .90f, 3.4f, 3.00f } },
        };
        for (const auto& e : GUNSHOT) make(e.id, TAKES, [g = e.g](std::vector<float>& o, Dice& d) { shot(o, d, g); });
        // the 81 guns: what a kind sounds like, then what an army makes of it
        static const struct { int kind; Shot_ g; } OWN[] = {
            { KD_ASSAULT, { 1.1f, 1.00f, 2700, .016f, .95f, .052f, 1.10f, 220, 70, .060f, .34f, .042f, .34f, .20f, 2.2f, .66f } },
            { KD_SNIPER, { 1.7f, 1.45f, 2400, .034f, 1.55f, .125f, 1.55f, 190, 44, .130f, .10f, .070f, .90f, .65f, 3.0f, 1.90f } },
            { KD_GRENADES, { .35f, .35f, 700, .030f, 1.90f, .060f, 1.70f, 210, 72, .070f, .55f, .090f, .20f, .18f, 2.0f, .55f } },
            { KD_BURST, { 1.2f, 1.10f, 3100, .013f, .85f, .042f, .95f, 240, 80, .048f, .42f, .034f, .30f, .18f, 2.1f, .56f } },
            { KD_SHOTGUN, { 1.1f, 1.15f, 1500, .034f, 1.75f, .120f, 1.65f, 150, 46, .120f, .10f, .060f, .64f, .40f, 3.0f, 1.25f } },
            { KD_MACHINE, { .9f, .92f, 1700, .020f, 1.30f, .066f, 1.45f, 170, 56, .072f, .55f, .038f, .38f, .22f, 2.5f, .66f } },
            { KD_SILENT, { .20f, .50f, 1050, .022f, .55f, .034f, .45f, 165, 78, .036f, .85f, .026f, .05f, .08f, 1.2f, .34f } },
            { KD_CANNON, { 1.4f, 1.20f, 1900, .024f, 1.45f, .085f, 1.50f, 190, 54, .090f, .30f, .060f, .55f, .32f, 2.9f, .95f } },
            { KD_FLAK, { .8f, .80f, 1150, .026f, 1.70f, .085f, 1.70f, 150, 50, .095f, .48f, .060f, .42f, .26f, 2.5f, .80f } },
            { KD_CARBINE, { 1.1f, 1.00f, 2900, .013f, .85f, .040f, .85f, 235, 82, .046f, .42f, .034f, .26f, .15f, 2.0f, .54f } },
            { KD_SMG, { .9f, .95f, 2700, .010f, .75f, .030f, .60f, 250, 105, .032f, .48f, .028f, .18f, .11f, 1.9f, .42f } },
            { KD_MARKSMAN, { 1.4f, 1.20f, 2700, .024f, 1.25f, .085f, 1.30f, 210, 56, .085f, .34f, .060f, .55f, .34f, 2.5f, 1.05f } },
            { KD_LIGHT, { 1.1f, .95f, 2700, .012f, .75f, .038f, .70f, 270, 95, .040f, .42f, .034f, .22f, .15f, 1.9f, .48f } },
            { KD_REVOLVER, { 1.5f, 1.25f, 2200, .022f, 1.25f, .075f, 1.25f, 210, 60, .080f, .12f, .090f, .55f, .34f, 2.8f, .95f } },
            { KD_MPISTOL, { .9f, .95f, 2900, .009f, .62f, .026f, .52f, 270, 112, .028f, .52f, .024f, .16f, .10f, 1.8f, .38f } },
            { KD_TUBED, { 1.1f, 1.00f, 2550, .016f, 1.00f, .054f, 1.15f, 215, 68, .062f, .40f, .044f, .34f, .20f, 2.2f, .66f } },
            { KD_HEAVY, { 1.7f, 1.50f, 1700, .048f, 2.00f, .190f, 2.00f, 150, 36, .200f, .10f, .090f, 1.00f, .80f, 3.4f, 2.40f } },
            { KD_TWINS, { 1.0f, .95f, 2800, .010f, .66f, .030f, .58f, 265, 104, .032f, .46f, .028f, .18f, .12f, 1.8f, .42f } },
        };
        auto armyOf = [](Shot_ s, int a) { // Halden low and long, Verdant short and dry, the Accord bright and clean
            if (a == 0) s.bright *= .82f, s.body *= 1.15f, s.bodyT *= 1.2f, s.thump *= 1.2f, s.hi *= .90f, s.lo *= .86f, s.drive *= 1.1f, s.mech *= 1.15f;
            else if (a == 1) s.bright *= 1.12f, s.crackT *= .82f, s.bodyT *= .80f, s.thump *= .85f, s.lo *= 1.14f, s.tail *= .75f, s.tailT *= .8f, s.mech *= 1.25f;
            else s.snap *= 1.2f, s.crack *= 1.12f, s.bright *= 1.32f, s.body *= .85f, s.hi *= 1.12f, s.mech *= .70f, s.drive *= .95f;
            return s;
        };
        for (const auto& e : OWN)
            for (int a = 0; a < 3; a++) make(S_KIT0 + e.kind * 3 + a, 2, [g = armyOf(e.g, a)](std::vector<float>& o, Dice& d) { shot(o, d, g); });
        for (int a = 0; a < 3; a++) { // what is driven by gas, a string, a motor or a spark
            const float p = a == 0 ? .84f : a == 1 ? 1.14f : 1.0f; // its pitch
            auto id = [a](int kind) { return S_KIT0 + kind * 3 + a; };
            auto puff = [&](int kind, float len, float tone, float half, float thump, float knock) { // compressed gas lets go, then the action
                make(id(kind), 2, [=](std::vector<float>& o, Dice& d) {
                    Filter q, z;
                    o.assign((size_t)(len * RATE), 0.0f);
                    for (size_t i = 0; i < o.size(); i++) {
                        const float t = i / (float)RATE, w = d.n();
                        q.go(w, (tone * .5f + tone * D(t, half)) * p, .9f), z.go(w, 210 * p, .8f);
                        o[i] = tanhf((w * D(t, .0016f) * .8f + q.ba * D(t, half) * 1.7f + z.lo * D(t, half * 1.2f) * 3 * thump + S((90 + 110 * D(t, .012f)) * p, t) * D(t, half * 1.3f) * thump) * 1.7f);
                    }
                    metal(o, d, { { .004f, 1500 * p, .008f, knock }, { .042f, 950 * p, .012f, knock * .8f } });
                });
            };
            puff(KD_NAIL, .22f, 2600, .016f, .5f, .55f), puff(KD_DART, .32f, 1900, .026f, .35f, .30f), puff(KD_RIVET, .50f, 1300, .040f, 1.3f, .95f);
            wave(id(KD_CROSSBOW), 2, .50f, [p](float t, Dice& d, Filter* q) { // the string, and the arms that stop it
                const float w = d.n();
                q[0].go(w, 420 * p, .9f), q[1].go(w, 3000, .8f);
                return tanhf((q[0].lo * D(t, .020f) * 4 + S(118 * p * (1 + .10f * D(t, .03f)), t) * D(t, .055f) + .5f * S(243 * p, t) * D(t, .040f) + q[1].ba * D(t, .007f)) * 1.5f) + q[1].ba * .18f * smooth(.01f, .05f, t) * D(t - .04f, .06f);
            });
            wave(id(KD_FLAME), 2, .46f, [p](float t, Dice& d, Filter* q) { // one breath of it: they run into each other
                const float w = d.n(), grain = rnd01(d.s) > .992f ? d.in(.3f, 1) : 0;
                q[0].go(w, (420 + 160 * S(9, t)) * p, .7f), q[1].go(w, 95 * p, .9f), q[2].go(grain * 7, 1700, 1);
                return tanhf((q[0].lo * 1.7f + q[1].lo * 2.6f + q[2].ba * .6f) * 1.5f) * sinf(PI * t / .46f);
            });
            wave(id(KD_BATON), 2, .30f, [p](float t, Dice& d, Filter* q) { return q[0].go(d.n(), (600 + 1700 * sinf(PI * tmin(1.0f, t / .22f))) * p, 1.6f), q[0].ba * sinf(PI * clampf(t / .24f, 0, 1)) + .10f * S(100 * p, t) * (S(1700, t) > .2f ? 1.0f : 0.0f) * smooth(.28f, .1f, t); });
            static const struct { int kind; float kick, hiss, low; } TUBE_[3] = { { KD_GUIDED, .7f, 1.2f, 66 }, { KD_BREACH, 1.7f, .55f, 52 }, { KD_ROCKET, 1.2f, 1.1f, 58 } };
            for (const auto& T : TUBE_)
                wave(id(T.kind), 2, 1.2f, [T, p](float t, Dice& d, Filter* q) {
                    const float w = d.n();
                    q[0].go(w, (500 + 1900 * smooth(.02f, .18f, t) * D(t - .18f, .45f)) * p, .8f), q[1].go(w, 170 * p, .8f);
                    return tanhf((w * D(t, .003f) + q[1].lo * D(t, .07f) * 5 * T.kick + S((T.low + 90 * D(t, .03f)) * p, t) * D(t, .09f) * T.kick) * 1.8f) + (q[0].lo + q[0].ba) * T.hiss * .85f * smooth(.03f, .10f, t) * D(t - .1f, .30f);
                });
        }
        wave(S_ZAP, 3, .38f, [](float t, Dice& d, Filter* q) { // a spark that bites: it stutters a hundred times a second
            const float w = d.n(), gate = S(100, t) + .4f * S(37, t) > .1f ? 1.0f : .15f;
            q[0].go(w, 3600, 1.4f), q[1].go(w * gate, 1300, 1.2f);
            return tanhf((q[0].hi * D(t, .004f) * 1.5f + (q[0].ba + q[1].ba * 1.4f) * gate * D(t, .11f) + S(100, t) * .5f * D(t, .08f)) * 2);
        });
        wave(S_FIZZ, 2, 2.2f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 2400 + 900 * D(t, .3f), .8f), q[1].go(d.n(), 420, .8f), (q[0].ba + q[1].lo * .8f) * smooth(0, .05f, t) * (.35f + .65f * D(t, .5f)) * smooth(2.2f, 1.1f, t); });
        wave(S_LOCK, 1, .09f, [](float t, Dice&, Filter*) { return (S(1180, t) + .3f * S(2360, t)) * smooth(0, .004f, t) * smooth(.09f, .06f, t); });
        wave(S_TUBE, 2, 1.3f, [](float t, Dice& d, Filter* q) { // the charge kicks it out, then the motor lights
            const float w = d.n();
            q[0].go(w, 500 + 1800 * smooth(.03f, .20f, t) * D(t - .2f, .5f), .8f), q[1].go(w, 160, .8f);
            return tanhf((w * D(t, .003f) + q[1].lo * D(t, .07f) * 5 + S(70 + 90 * D(t, .03f), t) * D(t, .08f)) * 1.8f) + (q[0].lo + q[0].ba) * .9f * smooth(.03f, .10f, t) * D(t - .1f, .32f);
        });
        // what is left of a battle after a few hundred meters
        wave(S_FAR, 3, .9f, [](float t, Dice& d, Filter* q) {
            const float w = d.n(), at = .035f;
            q[0].go(w, 520 * D(t, .20f) + 160, .8f), q[1].go(w, 1500, 1);
            return tanhf((q[0].lo * (D(t, .030f) * 2.4f + D(t - at, .045f) * 1.5f) + q[1].ba * D(t, .010f) * .35f) * 1.6f) + q[0].lo * smooth(0, .08f, t) * D(t, .22f) * .9f;
        });
        wave(S_FARBOOM, 2, 3.0f, [](float t, Dice& d, Filter* q) {
            const float w = d.n();
            q[0].go(w, 90 + 200 * D(t, .5f), .8f), q[1].go(q[0].lo, 28, .6f);
            return q[1].hi * smooth(0, .03f, t) * (D(t, .16f) * 2.6f + D(t, .75f) * (1 + .4f * S(3.1f, t) + .3f * S(5.3f, t))) + S(42, t) * D(t, .2f) * .3f;
        });
        make(S_BOOM, 3, [](std::vector<float>& o, Dice& d) { blast(o, d, 2.2f, 44, .17f, .55f, .9f); });
        make(S_BIGBOOM, 2, [](std::vector<float>& o, Dice& d) { blast(o, d, 4.0f, 31, .34f, 1.15f, 1.2f); });
        wave(S_TAIL, 2, 1.7f, [](float t, Dice& d, Filter* q) { // your own shot, coming back from the hills
            q[0].go(d.n(), 260 + 1100 * D(t, .22f), .7f), q[1].go(q[0].lo, 110, .6f);
            const float beat = 1 + .5f * D(fabsf(t - .19f), .03f) + .4f * D(fabsf(t - .37f), .04f) + .3f * D(fabsf(t - .62f), .05f);
            return q[1].hi * smooth(.004f, .05f, t) * D(t, .34f) * beat;
        });
        // your hands
        make(S_MAGOUT, 2, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE / 3, 0.0f);
            metal(o, d, { { .0f, 1700, .010f, .7f }, { .055f, 900, .014f, .9f } });
            Filter q;
            for (size_t i = 0; i < o.size(); i++) { const float t = i / (float)RATE; q.go(d.n(), 1400 + 2500 * t, 1.1f), o[i] += q.ba * smooth(.05f, .10f, t) * D(t - .10f, .045f) * .5f; }
        });
        make(S_MAGIN, 2, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE / 3, 0.0f);
            metal(o, d, { { .0f, 700, .010f, .45f }, { .050f, 820, .016f, 1.2f }, { .066f, 2100, .008f, .5f } });
        });
        make(S_BOLT, 2, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE * 2 / 5, 0.0f);
            metal(o, d, { { .0f, 1500, .012f, .7f }, { .095f, 1150, .018f, 1.3f }, { .110f, 2500, .012f, .6f } });
        });
        make(S_PUMP, 2, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE / 2, 0.0f);
            metal(o, d, { { .0f, 760, .016f, 1.0f }, { .030f, 1500, .010f, .4f }, { .150f, 640, .020f, 1.3f }, { .168f, 1800, .010f, .6f } });
            Filter q;
            for (size_t i = 0; i < o.size(); i++) { const float t = i / (float)RATE; q.go(d.n(), 1700, 1.2f), o[i] += q.ba * smooth(.02f, .06f, t) * smooth(.15f, .10f, t) * .35f; }
        });
        make(S_CASE, 3, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE / 2, 0.0f);
            metal(o, d, { { .0f, 3300, .030f, .9f }, { d.in(.09f, .13f), 3500, .024f, .5f }, { d.in(.17f, .22f), 3400, .018f, .3f }, { d.in(.24f, .28f), 3600, .014f, .2f } });
        });
        make(S_SWAP, 2, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE * 2 / 5, 0.0f);
            Filter q;
            for (size_t i = 0; i < o.size(); i++) { const float t = i / (float)RATE; q.go(d.n(), 700 + 900 * t, .8f), o[i] += q.ba * smooth(0, .07f, t) * smooth(.24f, .10f, t) * .9f; }
            metal(o, d, { { .19f, 900, .012f, .8f } });
        });
        wave(S_AIM, 2, .13f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 1500, .8f), q[0].ba * smooth(0, .035f, t) * smooth(.13f, .05f, t); });
        make(S_EMPTY, 1, [](std::vector<float>& o, Dice& d) { o.assign(RATE / 10, 0.0f), metal(o, d, { { .0f, 1900, .006f, 1 } }); });
        // what your shots do: short, dry and different, so they are told apart without looking
        wave(S_HIT, 3, .10f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 2400, .9f), tanhf((q[0].ba * D(t, .006f) * 2.2f + S(330 + 260 * D(t, .008f), t) * D(t, .017f)) * 1.5f); });
        make(S_HEAD, 2, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE / 4, 0.0f);
            metal(o, d, { { .0f, 2150, .030f, 1.1f } });
            for (size_t i = 0; i < o.size(); i++) { const float t = i / (float)RATE; o[i] += S(210 + 260 * D(t, .01f), t) * D(t, .028f) * .8f; }
        });
        wave(S_KILL, 2, .40f, [](float t, Dice& d, Filter* q) { // two blows, the second one lower
            const float b = t - .075f, w = d.n();
            q[0].go(w, 1300, .9f), q[1].go(w, 380, .9f);
            return tanhf((q[0].ba * (D(t, .009f) + D(b, .012f) * .9f) * 1.8f + S(230 + 200 * D(t, .01f), t) * D(t, .026f) + (S(74 + 130 * D(b, .02f), tmax(0.0f, b)) * 1.5f + q[1].lo * 1.4f) * D(b, .075f)) * 1.6f);
        });
        wave(S_HURT, 3, .26f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 480 * D(t, .06f) + 140, .9f), tanhf((q[0].lo * D(t, .040f) * 4 + S(66 + 90 * D(t, .02f), t) * D(t, .06f)) * 1.8f); });
        // feet on dry ground: the heel, then gravel under the sole
        wave(S_STEP, 3, .20f, [](float t, Dice& d, Filter* q) {
            const float w = d.n(), grain = rnd01(d.s) > .965f ? d.in(.4f, 1.6f) : 0;
            q[0].go(w, 190, .8f), q[1].go(grain * w * 6, 2300, .9f), q[2].go(w, 1500, .7f);
            return q[0].lo * D(t, .018f) * 3 + q[1].ba * (D(t, .03f) + .8f * smooth(.03f, .07f, t) * D(t - .06f, .03f)) + q[2].ba * .22f * smooth(.02f, .06f, t) * D(t - .05f, .025f);
        });
        wave(S_JUMP, 2, .20f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 700 + 2400 * t, .8f), q[0].ba * sinf(PI * t / .2f); });
        wave(S_LAND, 2, .34f, [](float t, Dice& d, Filter* q) {
            const float w = d.n();
            q[0].go(w, 260, .8f), q[1].go(w, 1900, .8f);
            return tanhf(q[0].lo * D(t, .035f) * 4 + S(58 + 50 * D(t, .02f), t) * D(t, .05f)) + q[1].ba * .35f * smooth(.02f, .05f, t) * D(t - .04f, .05f);
        });
        wave(S_DIRT, 3, .24f, [](float t, Dice& d, Filter* q) {
            const float w = d.n(), grain = rnd01(d.s) > .97f ? 1.0f : 0;
            q[0].go(w, 900 * D(t, .03f) + 300, .8f), q[1].go(grain * w * 5, 2600, 1);
            return q[0].lo * D(t, .016f) * 3 + q[1].ba * smooth(.02f, .05f, t) * D(t - .04f, .05f);
        });
        wave(S_WHIZ, 3, .20f, [](float t, Dice& d, Filter* q) { // it passes faster than sound: a snap, then the air behind it
            const float w = d.n();
            q[0].go(w, 5200 * D(t, .05f) + 700, 1.6f), q[1].go(w, 3000, .7f);
            return q[1].hi * D(t, .0016f) * 1.6f + q[0].ba * smooth(0, .006f, t) * D(t, .040f) * 1.2f;
        });
        make(S_CLANG, 3, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE * 4 / 5, 0.0f);
            metal(o, d, { { .0f, 330, .085f, 1.3f }, { .012f, 890, .050f, .6f } });
            for (size_t i = 0; i < o.size(); i++) { const float t = i / (float)RATE; o[i] = tanhf((o[i] + S(74 + 60 * D(t, .02f), t) * D(t, .07f)) * 1.4f); }
        });
        // abilities and tools: air, coils and valves instead of tones
        wave(S_BURN, 2, .36f, [](float t, Dice& d, Filter* q) {
            const float w = d.n();
            q[0].go(w, 900, .7f), q[1].go(w, 120, 1);
            return (q[0].lo * (1 + .3f * S(43, t)) + q[1].lo * 2) * smooth(0, .06f, t) * smooth(.36f, .16f, t);
        });
        wave(S_MEND, 1, .5f, [](float t, Dice& d, Filter* q) {
            q[0].go(d.n(), 1600 + 500 * S(7, t), 4);
            return (q[0].ba * .5f + (S(196, t) + .6f * S(294, t) + .25f * S(588, t)) * .30f * (.7f + .3f * S(14, t))) * sinf(PI * t / .5f);
        });
        wave(S_FADE, 1, .9f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 3800 * D(t, .28f) + 200, 2.2f), (q[0].ba * .9f + S(150 - 60 * t, t) * .25f) * sinf(PI * sqrtf(t / .9f)); });
        wave(S_SKIN, 1, .9f, [](float t, Dice& d, Filter* q) {
            q[0].go(d.n(), 200 + 2600 * smooth(0, .3f, t), 3);
            return tanhf(q[0].ba * smooth(0, .25f, t) * D(t - .28f, .10f) * 1.3f + (t > .28f ? S(82, t) * D(t - .28f, .14f) * 1.4f : 0) + (S(110, t) + .5f * S(166, t)) * .3f * smooth(.1f, .3f, t) * smooth(.9f, .5f, t));
        });
        wave(S_DOWN, 3, .6f, [](float t, Dice& d, Filter* q) { // somebody falls, with everything he carries
            const float w = d.n(), b = t - .20f;
            q[0].go(w, 300, .8f), q[1].go(w, 1500, .9f);
            return tanhf(q[0].lo * (D(t, .03f) * 2 + D(b, .05f) * 4) + S(62, t) * D(b, .06f)) + q[1].ba * .3f * D(b - .02f, .05f);
        });
        wave(S_SPAWN, 1, 1.1f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 150 + 1700 * smooth(0, .5f, t), 1.4f), tanhf(q[0].ba * smooth(0, .4f, t) * D(t - .45f, .12f) + (t > .45f ? S(64 + 60 * D(t - .45f, .03f), t) * D(t - .45f, .16f) * 1.5f : 0)); });
        // engines: half a second or so that swells and fades, one after the other without a gap
        wave(S_HUM, 1, .6667f, [](float t, Dice& d, Filter* q) {
            const float w = d.n(), f = 42, c = t * f - floorf(t * f), c2 = t * f * .5f - floorf(t * f * .5f);
            q[0].go((expf(-c * 7) * (1 + .4f * w) + .6f * expf(-c2 * 9)) * 2 - .5f, 420, .9f), q[1].go(w, 900, .7f);
            const float e = sinf(PI * t / .6667f);
            return (tanhf(q[0].lo * 1.6f) + q[1].ba * .16f) * e * e;
        });
        wave(S_FLY, 1, .6667f, [](float t, Dice& d, Filter* q) {
            const float w = d.n(), c = t * 21 - floorf(t * 21);
            q[0].go(w, 380 + 500 * expf(-c * 5), .8f), q[1].go(w, 2400, 3);
            const float e = sinf(PI * t / .6667f);
            return (q[0].lo * (.5f + 1.3f * expf(-c * 4)) + q[1].ba * .10f + S(147, t) * .07f) * e * e;
        });
        make(S_WALK, 3, [](std::vector<float>& o, Dice& d) { // a track link comes down
            o.assign(RATE * 2 / 5, 0.0f);
            metal(o, d, { { .0f, 480, .020f, .8f }, { d.in(.05f, .09f), 620, .016f, .5f } });
            Filter q;
            for (size_t i = 0; i < o.size(); i++) { const float t = i / (float)RATE; q.go(d.n(), 170, .9f), o[i] += q.lo * D(t, .06f) * 4; }
        });
        // the menu: a switch, a latch, a dull no
        wave(S_CLICK, 2, .06f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 1900, 1), q[0].ba * D(t, .003f) * 1.5f + S(240 + 200 * D(t, .004f), t) * D(t, .010f) * .8f; });
        wave(S_TICK, 1, .06f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 2600, 1.2f), q[0].ba * D(t, .004f) * 1.5f + S(520, t) * D(t, .009f) * .5f; });
        wave(S_NO, 1, .24f, [](float t, Dice& d, Filter* q) { return q[0].go(d.n(), 300, .9f), tanhf((q[0].lo * 2 + S(98, t)) * (D(t, .022f) + D(t - .095f, .030f))); });
        make(S_BUY, 1, [](std::vector<float>& o, Dice& d) {
            o.assign(RATE * 7 / 10, 0.0f);
            metal(o, d, { { .0f, 900, .012f, .6f }, { .07f, 1100, .012f, .7f }, { .14f, 1350, .012f, .8f }, { .24f, 520, .050f, 1.4f } });
            for (size_t i = 0; i < o.size(); i++) { const float t = i / (float)RATE; if (t > .24f) o[i] += S(80, t) * D(t - .24f, .09f) * 1.1f; }
        });
        // news of the war: horns and one deep drum
        auto call = [&](int id, float len, std::initializer_list<Knock> notes, float bright) { // at, tone, how long, how loud
            std::vector<Knock> l = notes;
            make(id, 1, [=](std::vector<float>& o, Dice& d) {
                Filter q, z;
                o.resize((size_t)(len * RATE));
                for (size_t i = 0; i < o.size(); i++) {
                    const float t = i / (float)RATE;
                    float x = 0;
                    for (const Knock& k : l)
                        if (t > k.at && t < k.at + k.ring) x += horn(k.f, t - k.at, k.ring, bright) * k.loud;
                    q.go(d.n(), 260, .8f), z.go(x, 2600, .6f);
                    o[i] = z.lo + (S(48 + 40 * D(t, .03f), t) * D(t, .25f) + q.lo * D(t, .04f) * 2) * .9f;
                }
                echoes(o, { { .19f, .25f }, { .33f, .18f }, { .52f, .12f } }, 1400);
            });
        };
        call(S_TAKEN, 2.6f, { { 0, 146.8f, .42f, .9f }, { 0, 220, .42f, .6f }, { .40f, 196, 1.5f, .9f }, { .40f, 293.7f, 1.5f, .7f }, { .40f, 98, 1.5f, .8f } }, .75f);
        call(S_LOST, 2.4f, { { 0, 146.8f, .60f, .9f }, { 0, 174.6f, .60f, .5f }, { .55f, 110, 1.4f, 1.0f }, { .55f, 130.8f, 1.4f, .6f }, { .55f, 55, 1.4f, .8f } }, .35f);
        call(S_WIN, 5.0f, { { 0, 146.8f, .5f, .8f }, { 0, 220, .5f, .6f }, { .45f, 174.6f, .5f, .8f }, { .45f, 261.6f, .5f, .6f }, { .90f, 196, .7f, .8f }, { .90f, 293.7f, .7f, .6f }, { 1.55f, 220, 2.8f, .9f }, { 1.55f, 293.7f, 2.8f, .8f }, { 1.55f, 440, 2.8f, .5f }, { 1.55f, 73.4f, 2.8f, 1.0f } }, .85f);
        call(S_BEACON, 1.7f, { { 0, 98, 1.1f, 1.0f }, { .04f, 146.8f, 1.1f, .7f } }, .55f);
        gang().run((int)jobs.size(), 1, [&](int i) {
            const Job& j = jobs[i];
            Dice d = { hash2(j.id, j.take, 4711) | 1 };
            j.f(snd[j.id][j.take], d), finish(snd[j.id][j.take]);
        });
    }

    // ---- the desk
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
        static float war[N * 2], own[N * 2];
        const float mv = musicVol, wd = wind;
        for (int i = 0; i < N; i++) {
            const float x = rnd01(r) * 2 - 1;
            float ml = 0, mr = 0;
            gust += (rnd01(r) - gust) * .00005f;
            const float f = .004f + .012f * gust;
            w1 += (x - w1) * f, w2 += (w1 - w2) * f * 1.6f;
            band.render(ml, mr);
            pour += (rain - pour) * .00003f;
            float ra = 0, rb = 0;
            if (pour > .01f) { // a broad hiss, and single drops close by
                const float y = rnd01(r) * 2 - 1;
                r1 += (x - r1) * .42f, r2 += (r1 - r2) * .05f, r3 += (y - r3) * .36f;
                if (rnd01(r) < .0011f) drop = .5f + .5f * rnd01(r);
                drop *= .975f;
                ra = ((r1 - r2) * .075f + drop * x * .05f) * pour, rb = ((r3 - r2) * .075f + drop * y * .035f) * pour;
            }
            war[i * 2] = w2 * .55f * wd + ml * mv + ra, war[i * 2 + 1] = w2 * .48f * wd + mr * mv + rb, own[i * 2] = own[i * 2 + 1] = 0;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) {
            Voice& v = voices[k];
            const std::vector<float>& s = *v.s;
            float* m = v.own ? own : war;
            bool done = false;
            for (int i = 0; i < N; i++, v.pos += v.rate) {
                if (v.pos < 0) continue;
                const size_t p = (size_t)v.pos;
                if (p + 1 >= s.size() || v.vol <= .001f) {
                    done = true;
                    break;
                }
                const float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * v.vol;
                v.vol -= v.vol * v.fade;
                v.zl += (x - v.zl) * v.lp;
                m[i * 2] += v.zl * v.l, m[i * 2 + 1] += v.zl * v.r;
            }
            if (done) voices[k] = voices.back(), voices.pop_back();
            else k++;
        }
        LeaveCriticalSection(&cs);
        const float vol = volume;
        for (int i = 0; i < N; i++) {
            // your own gun pushes the rest of the war down for a moment; then nothing gets louder than the card can take
            const float me_ = tmax(fabsf(own[i * 2]), fabsf(own[i * 2 + 1]));
            duck = me_ > duck ? duck + (me_ - duck) * .02f : duck * .99985f;
            const float under = 1 / (1 + 1.3f * duck);
            float l = war[i * 2] * under + own[i * 2], q = war[i * 2 + 1] * under + own[i * 2 + 1];
            const float pk = tmax(fabsf(l), fabsf(q));
            squeeze = pk > squeeze ? squeeze + (pk - squeeze) * .15f : squeeze * .9998f;
            const float g = squeeze > .75f ? .75f / squeeze : 1;
            l = tanhf(l * g * 1.15f) * vol, q = tanhf(q * g * 1.15f) * vol;
            o[i * 2] = (short)(clampf(l, -1, 1) * 31500), o[i * 2 + 1] = (short)(clampf(q, -1, 1) * 31500);
        }
    }
    void init() {
        quit = false;
        InitializeCriticalSection(&cs);
        synth();
        WAVEFORMATEX f = {};
        f.wFormatTag = WAVE_FORMAT_PCM, f.nChannels = 2, f.nSamplesPerSec = RATE, f.wBitsPerSample = 16, f.nBlockAlign = 4, f.nAvgBytesPerSec = RATE * 4;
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
    void add(int id, float l, float rr, float lp, float rate, float wait, bool own) {
        const int k = takes[id] < 2 ? 0 : (last[id] + 1 + (int)(rnd32(g_rng) % (u32)(takes[id] - 1))) % takes[id]; // never the same take twice
        last[id] = k;
        EnterCriticalSection(&cs);
        int same = 0, fresh = 0, count = 0;
        for (Voice& v : voices) {
            if (v.own != own) continue;
            count++;
            if (v.id != id) continue;
            same++, fresh += v.pos < 700 && v.pos >= 0;
            if (own && id == S_TAIL) v.fade = .0006f; // a new echo takes the old one's place
        }
        if (own ? count < MINE_ROOM && same < 9 : count < ROOM && same < 8 && fresh < 3) voices.push_back({ &snd[id][k], -(double)wait * RATE, rate, l, rr, lp, 0, 0, 1, id, own });
        LeaveCriticalSection(&cs);
    }
    void ui(int id, float g, float rate = 1, float wait = 0) {
        if (!ok) return;
        if (id == S_TAIL) add(id, g, g * .12f, 1, rate * .97f, wait, true), add(id, g * .12f, g, 1, rate * 1.03f, wait + .007f, true); // all around you
        else add(id, g, g, 1, rate, wait, true);
    }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) {
        const float d = len(rel);
        if (id >= S_KIT0 && GUN[G_KIT0 + id - S_KIT0].trait & (TR_AIR | TR_HUSH)) { if (d > 60) return; } // nobody hears those from far away
        else if ((id < S_TUBE || id >= S_KIT0) && d > 95) gain *= id == S_CANNON ? 1.6f : 1.1f, id = S_FAR; // the crack is lost on the way, the thump arrives
        if ((id == S_BOOM || id == S_BIGBOOM) && d > 170) id = S_FARBOOM;
        const float g = gain * 13 / (13 + d); // a battle over the next ridge is a rumble
        if (!ok || g < .008f || d > 420) return;
        const float pan = d > .3f ? clampf(dot(rel, right) / d, -1, 1) * .8f : 0;
        add(id, g * sqrtf(.5f * (1 - pan)) * 1.4f, g * sqrtf(.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1 + d * .016f), .06f, 1), rate, d / 343, false);
    }
};

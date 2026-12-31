// audio.h - every sound is worked out at startup from sines and noise and mixed by hand into waveOut. The music is made up while it plays:
// a slow six-eight over a drone, like a rowing song with nobody left to sing it; drums and a bass line come in with the fighting.
#pragma once
#include <windows.h>
#include <mmsystem.h>
#include "game.h"

struct Band {
    static const int RATE = 44100;
    volatile float want = 0, muffle = 0; // 0 peace, 1 war
    float heat = 0, mf = 0, lpL = 0, lpR = 0;
    u32 r = 777;
    int step = 0, bar = 0, left = 0, root = 0;
    struct Note {
        int kind; // 0 string, 1 pulse, 2 bell, 3 drum, 4 snare, 5 hat, 6 bass
        float f, t, len, v, pan, a, b, c;
    };
    std::vector<Note> n;
    std::vector<float> echo = std::vector<float>(RATE * 2, 0.0f);
    int ep = 0;
    float R() { return rnd01(r); }
    static float hz(int k) { return 55.0f * powf(2, k / 12.0f); }
    void add(int kind, float f, float len, float v, float pan) {
        if (n.size() < 48) n.push_back({ kind, f, 0, len, v, pan, 0, 0, 0 });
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
            add(0, hz(root), l, .10f, -.3f), add(0, hz(c + 19), l, .075f, .4f), add(0, hz(c + 12), l, .08f, 0);
            if (h > .3f) add(0, hz(c + 24), l, .05f, .2f);
        }
        if (step % 3 == 0) add(1, hz(c + (step == 9 ? 7 : 0)), .20f, .08f + .08f * h, step % 6 ? .3f : -.3f);
        // a tune that wanders by steps and rests on the heaves
        if ((step == 0 || step == 4 || step == 6 || step == 10) && bar % 4 != 3 && R() < (h < .4f ? .62f : .34f)) {
            at += (int)(R() * 5) - 2;
            at = at < 0 ? 1 : at > 11 ? 9 : at;
            add(2, hz(root + 24 + SC[at % 7] + 12 * (at / 7)), 2.6f, .075f, R() * .8f - .4f);
        }
        if (h > .25f) {
            if (step == 0 || step == 6 || (h > .6f && (step == 4 || step == 10))) add(3, 0, .4f, .55f * h + .15f, 0);
            if (step == 6 || (h > .75f && step == 11)) add(4, 0, .22f, .24f * h, .1f);
            if (h > .5f) add(5, 0, .05f, (step % 3 ? .03f : .06f) * h, .35f);
            if (step % 6 == 0 || step % 6 == 2 || step % 6 == 3 || step % 6 == 5) add(6, hz(c - 12 + (step == 11 ? 7 : step == 5 ? 10 : 0)), .22f, .24f * h, 0);
        } else if (step == 0 || (step == 6 && bar % 2))
            add(3, 0, .5f, step ? .12f : .22f, 0);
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
            case 0: { // three saws a little apart, through a slow filter
                q.a += q.f * dt, q.b += q.f * 1.004f * dt;
                q.a -= floorf(q.a), q.b -= floorf(q.b);
                float s = q.a + q.b - 1, e = tmin(1.0f, t / 1.4f) * tmin(1.0f, (q.len - t) / .8f);
                q.c += (s - q.c) * (.025f + .05f * heat + .012f * sinf(t * .9f));
                x = q.c * tmax(0.0f, e);
                break;
            }
            case 1:
                q.a += q.f * dt;
                q.a -= floorf(q.a);
                q.c += ((q.a < .3f ? 1.0f : -.43f) - q.c) * (.03f + .16f * expf(-t * 22));
                x = q.c * expf(-t * 16) * tmin(1.0f, t * 500);
                break;
            case 2: x = (sinf(2 * PI * q.f * t) + .35f * sinf(2 * PI * q.f * 2.756f * t) * expf(-t * 5)) * expf(-t * 2.3f) * tmin(1.0f, t * 300); break;
            case 3:
                q.a += (44 + 95 * expf(-t * 26)) * dt;
                x = sinf(2 * PI * q.a) * expf(-t * 9) * 1.5f;
                break;
            case 4: {
                float w = R() * 2 - 1;
                q.c += (w - q.c) * .45f;
                x = q.c * expf(-t * 17) + .4f * sinf(2 * PI * 172 * t) * expf(-t * 24);
                break;
            }
            case 5: {
                float w = R() * 2 - 1;
                q.c += (w - q.c) * .3f;
                x = (w - q.c) * expf(-t * 70);
                break;
            }
            case 6:
                q.a += q.f * dt;
                q.a -= floorf(q.a);
                q.c += (q.a * 2 - 1 - q.c) * (.04f + .12f * expf(-t * 12));
                x = q.c * expf(-t * 6) * tmin(1.0f, t * 400);
                break;
            }
            q.t += dt;
            x *= q.v;
            l += x * (1 - tmax(0.0f, q.pan)), rr += x * (1 + tmin(0.0f, q.pan));
            if (q.t > q.len) n[i] = n.back(), n.pop_back(), i--;
        }
        const int D = (int)echo.size();
        float e0 = echo[(ep + D - 21600) % D], e1 = echo[(ep + D - 28800) % D];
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
    volatile float volume = 1, musicVol = .5f, wind = .3f;
    float w1 = 0, w2 = 0, gust = .4f;
    u32 r = 99991;
    Band band;

    float n() { return rnd01(r) * 2 - 1; }
    template <class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE));
        size_t m = snd[id].size();
        float pk = 1e-6f;
        for (size_t i = 0; i < m; i++) snd[id][i] = f(i / (float)RATE), pk = tmax(pk, fabsf(snd[id][i]));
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
        auto seq = [&](float t, std::initializer_list<float> f, float d, float fall) {
            int i = tmin((int)(t / d), (int)f.size() - 1);
            float q = t - i * d;
            return (S(f.begin()[i], t) + .35f * S(f.begin()[i] * 2, t) + .12f * S(f.begin()[i] * 3, t)) * expf(-q * fall) * tmin(1.0f, q * 300);
        };
        make(S_CLICK, .05f, [&](float t) { return (S(780, t) + .4f * n()) * expf(-t * 90); });
        make(S_NO, .2f, [&](float t) { return (S(146, t) > 0 ? .5f : -.5f) * expf(-t * 15) + (S(138, t) > 0 ? .4f : -.4f) * expf(-t * 15); });
        make(S_BUY, .8f, [&](float t) { return seq(t, { 392, 587, 784 }, .10f, 7) + .3f * S(196, t) * expf(-t * 6); });
        make(S_HIT, .07f, [&](float t) { return (S(1750, t) + .6f * n()) * expf(-t * 75); });
        make(S_HEAD, .16f, [&](float t) { return (S(2350, t) + .6f * S(3525, t)) * expf(-t * 30) * tmin(1.0f, t * 900); });
        make(S_KILL, .30f, [&](float t) { return seq(t, { 740, 494 }, .06f, 15) + n() * .3f * expf(-t * 60); });
        Z();
        make(S_HURT, .18f, [&](float t) { return lp(a, .12f) * 3 * expf(-t * 26) + S(120 - 200 * t, t) * expf(-t * 22); });
        Z();
        make(S_STEP, .12f, [&](float t) { return lp(a, .16f) * expf(-t * 42) + .25f * (n() - lp(b, .5f)) * expf(-t * 30); });
        Z();
        make(S_JUMP, .16f, [&](float t) { return lp(a, .22f) * sinf(PI * t / .16f); });
        Z();
        make(S_LAND, .26f, [&](float t) { return lp(a, .08f) * 3 * expf(-t * 22) + S(70, t) * expf(-t * 25); });
        make(S_RELOAD, .5f, [&](float t) { return n() * (expf(-t * 90) + (t > .12f ? expf(-(t - .12f) * 70) : 0)) * .7f + S(900, t) * expf(-t * 60) * .5f; });
        make(S_RELOADED, .22f, [&](float t) { return n() * (expf(-t * 100) + (t > .06f ? 1.3f * expf(-(t - .06f) * 80) : 0)) + S(520, t) * expf(-t * 45) * .6f; });
        make(S_EMPTY, .05f, [&](float t) { return (S(2100, t) + n()) * expf(-t * 120); });
        Z();
        make(S_BURN, .30f, [&](float t) { return lp(a, .16f) * 2 * sinf(PI * t / .30f) + .2f * S(95, t) * sinf(PI * t / .30f); });
        make(S_MEND, .45f, [&](float t) { return (S(523, t) + .7f * S(784, t) + .4f * S(1046.5f + 6 * S(6, t), t)) * sinf(PI * t / .45f) * .7f; });
        Z();
        make(S_FADE, .8f, [&](float t) { return (S(900 - 700 * t, t) * .4f + lp(a, .3f) * .5f) * sinf(PI * t / .8f); });
        make(S_SKIN, .7f, [&](float t) { return (S(180 + 420 * smooth(0, .4f, t), t) + .5f * S(271 + 630 * smooth(0, .4f, t), t)) * sinf(PI * t / .7f); });
        make(S_CLANG, .6f, [&](float t) { return (S(311, t) + .8f * S(497, t) + .6f * S(823, t) + .4f * S(1361, t)) * expf(-t * 9) + n() * expf(-t * 60); });
        Z();
        make(S_DIRT, .16f, [&](float t) { return lp(a, .30f) * expf(-t * 36); });
        Z();
        make(S_WALK, .34f, [&](float t) { return lp(a, .05f) * 4 * expf(-t * 16) + S(58, t) * expf(-t * 15) + S(420, t) * .12f * expf(-t * 30); });
        make(S_HUM, .5f, [&](float t) { return (fmodf(t * 118, 1.0f) - .5f + .6f * S(236, t) + .4f * S(357, t) + .15f * n()) * sinf(PI * t / .5f); });
        Z();
        make(S_FLY, .5f, [&](float t) { return (lp(a, .10f) * 2.4f + .35f * S(164, t) + .2f * S(249, t)) * sinf(PI * t / .5f); });
        make(S_TAKEN, 1.9f, [&](float t) { return seq(t, { 294, 440, 587, 440, 587, 880 }, .16f, 3) + .3f * (S(146.8f, t) + S(220, t)) * expf(-t * 1.6f); });
        make(S_LOST, 1.6f, [&](float t) { return seq(t, { 440, 349, 294, 220 }, .20f, 3) + .3f * S(110, t) * expf(-t * 2); });
        make(S_BEACON, 1.4f, [&](float t) { return (S(440, t) + .5f * S(662, t) + .35f * S(1187, t) + .2f * S(1893, t)) * expf(-t * 2.6f); });
        make(S_TICK, .08f, [&](float t) { return S(1320, t) * expf(-t * 60); });
        Z();
        make(S_DOWN, .4f, [&](float t) { return lp(a, .16f) * 2 * expf(-t * 14) + S(180 - 220 * t, t) * expf(-t * 12) * .6f; });
        make(S_SPAWN, .9f, [&](float t) { return (S(147 + 294 * smooth(0, .5f, t), t) + .6f * S(220 + 440 * smooth(0, .5f, t), t)) * tmin(1.0f, t * 9) * expf(-tmax(0.0f, t - .4f) * 7); });
        Z();
        make(S_WHIZ, .20f, [&](float t) { return (n() - lp(a, .5f)) * sinf(PI * t / .2f) * .5f + S(1900 - 5200 * t, t) * sinf(PI * t / .2f) * .4f; });
        auto shot = [&](float t, float body, float crack, float tail) {
            float x = n();
            a += (x - a) * (.05f + .75f * expf(-t * crack)), b += (x - b) * .035f, c += (x - c) * .10f;
            return a * expf(-t * crack * .5f) * 1.4f + S(body * expf(-t * 7) + 36, t) * expf(-t * 15) + b * expf(-t * 12) * 2.5f + (t > .07f ? c * expf(-(t - .07f) * tail) * .4f : 0);
        };
        Z();
        make(S_RIFLE, .26f, [&](float t) { return shot(t, 210, 95, 16); });
        Z();
        make(S_HEAVY, .24f, [&](float t) { return shot(t, 150, 80, 18); });
        Z();
        make(S_PISTOL, .22f, [&](float t) { return shot(t, 290, 120, 20); });
        Z();
        make(S_LONG, .95f, [&](float t) { return shot(t, 160, 48, 4.5f); });
        Z();
        make(S_SCATTER, .55f, [&](float t) { return shot(t, 115, 40, 8); });
        Z();
        make(S_TUBE, .7f, [&](float t) { return lp(a, .28f) * tmin(1.0f, t * 40) * expf(-t * 5) * 1.5f + S(500 + 700 * t, t) * .15f * expf(-t * 5) + n() * expf(-t * 60) * .6f; });
        Z();
        make(S_CANNON, 1.4f, [&](float t) { return shot(t, 84, 22, 3); });
        auto boom = [&](float t, float lo, float fall) {
            float x = n();
            b += (x - b) * (.02f + .25f * expf(-t * 12)), c += (x - c) * .014f;
            return b * expf(-t * fall) * 2 + c * expf(-t * fall * .5f) * 3.2f + S(lo - lo * .3f * t, t) * expf(-t * fall);
        };
        Z();
        make(S_BOOM, 1.0f, [&](float t) { return boom(t, 74, 7); });
        Z();
        make(S_BIGBOOM, 2.4f, [&](float t) { return boom(t, 50, 2.6f) + (t > .15f ? n() * (rnd01(r) > .992f ? 1 : 0) * expf(-t * 2) : 0); });
        make(S_WIN, 3.4f, [&](float t) { return seq(t, { 294, 440, 587, 698, 587, 880, 1175 }, .20f, 2.2f) + .4f * (S(146.8f, t) + S(220, t) + S(293.7f, t)) * smooth(1, 1.4f, t) * expf(-tmax(0.0f, t - 1.6f) * 1.5f); });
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
        const float mv = musicVol, wd = wind;
        for (int i = 0; i < N; i++) {
            float x = n(), ml = 0, mr = 0;
            gust += (n() * .5f + .5f - gust) * .00005f;
            const float f = .004f + .012f * gust;
            w1 += (x - w1) * f, w2 += (w1 - w2) * f * 1.6f;
            band.render(ml, mr);
            m[i * 2] = w2 * .55f * wd + ml * mv, m[i * 2 + 1] = w2 * .48f * wd + mr * mv;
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
                m[i * 2] += v.zl * v.l, m[i * 2 + 1] += v.zl * v.r;
                v.pos += v.rate;
            }
            if (done) voices[k] = voices.back(), voices.pop_back();
            else k++;
        }
        LeaveCriticalSection(&cs);
        const float vol = volume;
        for (int i = 0; i < N * 2; i++) {
            float x = m[i] * vol;
            x = x / (1 + fabsf(x) * .6f) * 1.25f;
            o[i] = (short)(clampf(x, -1, 1) * 32000);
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
    void add(int id, float l, float rr, float lp, float rate) {
        if (!ok) return;
        EnterCriticalSection(&cs);
        int same = 0, fresh = 0;
        for (const Voice& v : voices)
            if (v.id == id) same++, fresh += v.pos < 900;
        if (voices.size() < 56 && same < 7 && fresh < 2) voices.push_back({ &snd[id], 0, rate, l, rr, lp, 0, id });
        LeaveCriticalSection(&cs);
    }
    void ui(int id, float g, float rate = 1) { add(id, g, g, 1, rate); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) {
        float d = len(rel), g = gain * 13 / (13 + d); // a battle over the next ridge is a rumble
        if (g < .008f || d > 420) return;
        float pan = d > .3f ? clampf(dot(rel, right) / d, -1, 1) * .75f : 0;
        add(id, g * sqrtf(.5f * (1 - pan)) * 1.4f, g * sqrtf(.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1 + d * .012f), .06f, 1), rate);
    }
};

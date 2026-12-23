// audio.h - every sound is worked out at startup from sines and noise and mixed by hand into waveOut. The music is made up while it plays:
// slow strings and a low pulse while you build, drums and a bass line as soon as there is fighting.
#pragma once
#include <windows.h>
#include <mmsystem.h>
#include "base.h"

enum { SN_CLICK, SN_SELECT, SN_ORDER, SN_ATTACK, SN_PLACE, SN_NO, SN_READY, SN_BUILT, SN_UPGRADE, SN_ALARM, SN_CUT, SN_RIFLE, SN_ROCKET, SN_SHELL, SN_ARC, SN_BEAM, SN_BOLT, SN_BOMB, SN_BOOM, SN_BIG, SN_TICK, SN_DIE, SN_POWER, SN_SCAN, SN_BARRAGE, SN_COLLAPSE, SN_WIN, SN_LOSE, SN_CHAT, SN_GROUP, SN_DROP, SN_COUNT };
static const char* const SNAME[SN_COUNT] = { "click", "select", "order", "attack", "place", "no", "ready", "built", "upgrade", "alarm", "cut", "rifle", "rocket", "shell", "arc", "beam", "bolt", "bomb", "boom", "big", "tick", "die", "power", "scan", "barrage", "collapse", "win", "lose", "chat", "group", "drop" };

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
    void tick() { // sixteen to a bar, 92 to the minute
        static const int CH[8] = { 0, 0, 8, 8, 3, 3, 10, 7 }, THIRD[8] = { 3, 3, 4, 4, 4, 4, 4, 3 };
        static const int SC[5] = { 0, 3, 5, 7, 10 };
        const float h = heat;
        const int c = root + CH[bar / 2 % 8], t3 = THIRD[bar / 2 % 8];
        const float beat = 60.0f / 92 / 4;
        if (step == 0 && bar % 32 == 0) root = (int)(R() * 4) - 2;
        if (step == 0 && bar % 2 == 0) {
            const float l = beat * 32 + .8f;
            add(0, hz(c + 12), l, .10f, -.4f), add(0, hz(c + 12 + t3), l, .075f, .4f), add(0, hz(c + 19), l, .08f, 0);
            if (h > .3f) add(0, hz(c + 24), l, .05f, .2f);
        }
        if (step % 2 == 0) add(1, hz(c + (step % 8 == 6 ? 12 : 0)), .16f, .07f + .10f * h, step % 4 ? .3f : -.3f);
        if (R() < (h < .4f ? .13f : .06f) && step % 2 == 0) add(2, hz(root + 36 + SC[(int)(R() * 5)] + (R() < .3f ? 12 : 0)), 2.5f, .06f, R() * 1.4f - .7f);
        if (h > .25f) {
            if (step == 0 || step == 6 || step == 10 || (h > .7f && step == 14)) add(3, 0, .4f, .55f * h + .15f, 0);
            if (step == 4 || step == 12) add(4, 0, .22f, .22f * h, .1f);
            if (step % 2 == 0 || h > .7f) add(5, 0, .05f, .05f * h, .35f);
            if (step % 4 != 1) add(6, hz(c - 12 + (step == 14 ? 10 : step == 7 ? 7 : 0)), .2f, .24f * h, 0);
        } else if (step == 0 && bar % 2 == 0)
            add(3, 0, .5f, .22f, 0);
        step = (step + 1) & 15;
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
    std::vector<float> snd[SN_COUNT];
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
        make(SN_CLICK, .05f, [&](float t) { return (S(780, t) + .4f * n()) * expf(-t * 90); });
        make(SN_SELECT, .09f, [&](float t) { return (S(620, t) + .5f * S(930, t)) * expf(-t * 45) * tmin(1.0f, t * 900); });
        make(SN_ORDER, .12f, [&](float t) { return seq(t, { 520, 780 }, .035f, 34); });
        make(SN_ATTACK, .16f, [&](float t) { return seq(t, { 392, 311, 392 }, .036f, 30) + n() * expf(-t * 80) * .3f; });
        Z();
        make(SN_PLACE, .42f, [&](float t) { return lp(a, .06f) * 3 * expf(-t * 16) + S(82 - 40 * t, t) * expf(-t * 13) + S(1240, t) * .15f * expf(-t * 26); });
        make(SN_NO, .2f, [&](float t) { return (S(146, t) > 0 ? .5f : -.5f) * expf(-t * 15) + (S(138, t) > 0 ? .4f : -.4f) * expf(-t * 15); });
        make(SN_READY, .34f, [&](float t) { return seq(t, { 587, 880 }, .07f, 13); });
        make(SN_BUILT, .8f, [&](float t) { return seq(t, { 392, 523, 659 }, .10f, 7) + .3f * S(196, t) * expf(-t * 6); });
        make(SN_UPGRADE, 1.3f, [&](float t) { return seq(t, { 440, 554, 659, 880, 1109 }, .09f, 5); });
        make(SN_ALARM, .75f, [&](float t) { return ((S(660, t) > 0 ? .4f : -.4f) + S(990, t) * .6f) * (fmodf(t, .25f) < .13f ? 1.0f : 0.0f) * tmin(1.0f, fmodf(t, .25f) * 200); });
        Z();
        make(SN_CUT, .32f, [&](float t) { return (n() - lp(a, .35f)) * sinf(PI * tmin(1.0f, t / .16f)) * .9f + (t > .10f ? S(1175, t) * expf(-(t - .1f) * 18) * .5f : 0); });
        auto shot = [&](float t, float body, float crack, float tail) {
            float x = n();
            a += (x - a) * (.05f + .75f * expf(-t * crack)), b += (x - b) * .035f, c += (x - c) * .10f;
            return a * expf(-t * crack * .5f) * 1.4f + S(body * expf(-t * 7) + 36, t) * expf(-t * 15) + b * expf(-t * 12) * 2.5f + (t > .07f ? c * expf(-(t - .07f) * tail) * .4f : 0);
        };
        Z();
        make(SN_RIFLE, .26f, [&](float t) { return shot(t, 210, 95, 16); });
        Z();
        make(SN_ROCKET, .7f, [&](float t) { return lp(a, .28f) * tmin(1.0f, t * 40) * expf(-t * 5) * 1.5f + S(500 + 700 * t, t) * .15f * expf(-t * 5) + n() * expf(-t * 60) * .6f; });
        Z();
        make(SN_SHELL, .9f, [&](float t) { return shot(t, 120, 32, 5); });
        Z();
        make(SN_ARC, 1.6f, [&](float t) { return shot(t, 78, 20, 2.8f) + lp(b, .02f) * 2 * expf(-t * 4); });
        make(SN_BEAM, .5f, [&](float t) { return (fmodf(t * (330 - 200 * t), 1.0f) - .5f + .6f * S(1320 - 700 * t, t) + n() * .3f) * expf(-t * 8) * tmin(1.0f, t * 200); });
        make(SN_BOLT, .2f, [&](float t) { return (S(1500 - 5200 * t, t) + .5f * S(760 - 2500 * t, t) + n() * .25f) * expf(-t * 24); });
        make(SN_BOMB, .6f, [&](float t) { return S(1300 - 1500 * t, t) * .5f * sinf(PI * t / .6f) + n() * .06f; });
        auto boom = [&](float t, float lo, float fall) {
            float x = n();
            b += (x - b) * (.02f + .25f * expf(-t * 12)), c += (x - c) * .014f;
            return b * expf(-t * fall) * 2 + c * expf(-t * fall * .5f) * 3.2f + S(lo - lo * .3f * t, t) * expf(-t * fall);
        };
        Z();
        make(SN_BOOM, 1.0f, [&](float t) { return boom(t, 74, 7); });
        Z();
        make(SN_BIG, 2.4f, [&](float t) { return boom(t, 50, 2.6f) + (t > .15f ? n() * (rnd01(r) > .992f ? 1 : 0) * expf(-t * 2) : 0); });
        make(SN_TICK, .06f, [&](float t) { return (S(2300, t) + n()) * expf(-t * 95); });
        Z();
        make(SN_DIE, .4f, [&](float t) { return lp(a, .16f) * 2 * expf(-t * 14) + S(180 - 220 * t, t) * expf(-t * 12) * .6f; });
        make(SN_POWER, .9f, [&](float t) { return (S(220 + 520 * smooth(0, .5f, t), t) + .6f * S(331 + 780 * smooth(0, .5f, t), t)) * tmin(1.0f, t * 9) * expf(-tmax(0.0f, t - .45f) * 7); });
        make(SN_SCAN, 1.2f, [&](float t) { return S(1760, t) * expf(-fmodf(t, .3f) * 16) * expf(-t * 1.5f) + .2f * S(880, t) * expf(-t * 4); });
        Z();
        make(SN_BARRAGE, 2.2f, [&](float t) { return S(1900 - 780 * t, t) * .4f * smooth(0, 1.6f, t) * smooth(2.2f, 2.0f, t) + (n() - lp(a, .3f)) * .3f * smooth(.4f, 2, t); });
        Z();
        make(SN_COLLAPSE, 3.6f, [&](float t) { return lp(a, .012f) * 6 * sinf(PI * t / 3.6f) + (S(41, t) + .6f * S(61.7f, t)) * sinf(PI * t / 3.6f) + (S(311, t) + S(233, t)) * .25f * expf(-fmodf(t, 1.2f) * 3); });
        make(SN_WIN, 3.2f, [&](float t) { return seq(t, { 392, 523, 659, 784, 659, 784, 1047 }, .19f, 2.2f) + .4f * (S(261.6f, t) + S(329.6f, t) + S(392, t)) * smooth(1, 1.4f, t) * expf(-tmax(0.0f, t - 1.5f) * 1.6f); });
        make(SN_LOSE, 3.2f, [&](float t) { return seq(t, { 392, 370, 330, 294, 247 }, .32f, 2) + .4f * (S(82.4f, t) + S(98, t) + S(123.5f, t)) * smooth(1, 1.7f, t) * expf(-tmax(0.0f, t - 1.7f) * 1.5f); });
        make(SN_CHAT, .2f, [&](float t) { return seq(t, { 988, 1319 }, .06f, 20) * .8f; });
        make(SN_GROUP, .13f, [&](float t) { return seq(t, { 698, 698, 1047 }, .03f, 32); });
        Z();
        make(SN_DROP, .16f, [&](float t) { return lp(a, .3f) * expf(-t * 34) + S(300, t) * expf(-t * 50) * .5f; });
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
        float d = len(rel), g = gain * 22 / (22 + d); // you hover high up, so it carries further than on foot
        if (g < .008f || d > 170) return;
        float pan = d > .3f ? clampf(dot(rel, right) / d, -1, 1) * .75f : 0;
        add(id, g * sqrtf(.5f * (1 - pan)) * 1.4f, g * sqrtf(.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1 + d * .012f), .06f, 1), rate);
    }
};

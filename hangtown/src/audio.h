// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
// The wind follows your speed, the rope whirrs when it reels, and jungle.h plays the music.
#pragma once
#include <stddef.h>
#include "jungle.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd {
    S_SHOT,
    S_HOOK,
    S_BITE,
    S_LETGO,
    S_JUMP,
    S_DASH,
    S_LAND,
    S_STEP,
    S_HIT,
    S_KILL,
    S_BOOM,
    S_BOLT,
    S_LASER,
    S_CHARGE,
    S_HURT,
    S_FALL,
    S_ORB,
    S_BUY,
    S_NO,
    S_UI,
    S_RELOAD,
    S_DRY,
    S_LEVEL,
    S_DEAD,
    S_WARP,
    S_CLANG,
    S_ROCKET,
    S_COUNT
};

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice {
        const std::vector<float>* s;
        double pos, rate;
        float l, r, lp, zl;
        int delay;
    };
    std::vector<float> snd[S_COUNT];
    std::vector<Voice> voices;
    CRITICAL_SECTION cs;
    HWAVEOUT dev;
    WAVEHDR hdr[BUFS];
    short buf[BUFS][N * 2];
    HANDLE ev, th;
    volatile bool quit;
    bool ok;
    volatile float volume;
    float wind, w1, w2, gust;
    u32 r;
    volatile float speed, reel, intensity, musicVol, windVol;
    float sm, rs, rp;
    Jungle jungle;

    float n() { return rnd01(r) * 2 - 1; }
    template <class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE));
        for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f;
        for (float x : snd[id]) pk = tmax(pk, fabsf(x));
        size_t m = snd[id].size();
        for (size_t i = 0; i < m; i++) {
            float e = tmin(1.0f, (m - i) / 400.0f);
            snd[id][i] *= e / pk;
        }
    }
    void synth() {
        r = 99991;
        float a = 0, b = 0, c = 0;
        auto S = [](float f, float t) { return sinf(2 * PI * f * t); };
        make(S_SHOT, .42f, [&](float t) {
            float x = n();
            a += (x - a) * .6f;
            b += (x - b) * (.06f + .35f * expf(-t * 45));
            return a * expf(-t * 110) * 1.3f + b * expf(-t * 24) * 1.7f + S(120 - 160 * t, t) * expf(-t * 26) * .9f;
        });
        a = b = 0;
        make(S_HOOK, .30f, [&](float t) {
            float x = n();
            a += (x - a) * .3f;
            return (x - a) * expf(-t * 30) * .7f + S(500 + 1500 * t, t) * .25f * expf(-t * 12) + S(160, t) * expf(-t * 40);
        });
        a = 0;
        make(S_BITE, .32f, [&](float t) {
            return n() * expf(-t * 120) + (S(1450, t) + .6f * S(2310, t) + .4f * S(3720, t)) * .35f * expf(-t * 22) +
                   S(95, t) * expf(-t * 30);
        });
        make(S_LETGO, .30f, [&](float t) {
            float x = n();
            a += (x - a) * (.12f + t);
            return (x - a) * sinf(PI * tmin(1.0f, t / .3f)) * .7f;
        });
        a = 0;
        make(S_JUMP, .20f, [&](float t) {
            a += (n() - a) * .2f;
            return a * expf(-t * 22) + S(150 + 500 * t, t) * .35f * expf(-t * 14);
        });
        a = 0;
        make(S_DASH, .42f, [&](float t) {
            float x = n();
            a += (x - a) * (.5f - t);
            return a * expf(-t * 8) * tmin(1.0f, t * 60) + S(300 - 400 * t, t) * .25f * expf(-t * 9);
        });
        a = 0;
        make(S_LAND, .25f, [&](float t) {
            a += (n() - a) * .08f;
            return a * 3 * expf(-t * 25) + S(62, t) * expf(-t * 30);
        });
        a = 0;
        make(S_STEP, .12f, [&](float t) {
            a += (n() - a) * .18f;
            return a * expf(-t * 45);
        });
        a = 0;
        make(S_HIT, .07f, [&](float t) { return (S(1900, t) + .5f * n()) * expf(-t * 70); });
        make(S_KILL, .5f, [&](float t) {
            return (S(392, t) + .7f * S(587.3f, t) + .4f * S(1174, t) * expf(-t * 8)) * expf(-t * 7) * tmin(1.0f, t * 300);
        });
        make(S_BOOM, 1.2f, [&](float t) {
            float x = n();
            b += (x - b) * (.02f + .25f * expf(-t * 12));
            c += (x - c) * .015f;
            return b * expf(-t * 6) * 2 + c * expf(-t * 3) * 3 + S(70 - 25 * t, t) * expf(-t * 7);
        });
        b = c = 0;
        make(S_BOLT, .30f, [&](float t) { return (S(720 - 1500 * t, t) + .4f * S(1090 - 2100 * t, t)) * expf(-t * 14); });
        make(S_LASER, .6f,
             [&](float t) { return (S(1500 - 2000 * t, t) * .5f + S(220, t) + n() * .5f * expf(-t * 25)) * expf(-t * 8); });
        make(S_CHARGE, 1.1f, [&](float t) {
            return (S(260 + 420 * t * t, t) + .5f * S(525 + 845 * t * t, t)) * tmin(1.0f, t * 3) * .7f *
                   (.6f + .4f * S(8 + 14 * t, t));
        });
        make(S_HURT, .35f, [&](float t) {
            a += (n() - a) * .25f;
            return a * expf(-t * 18) * 1.4f + S(115 - 110 * t, t) * expf(-t * 12);
        });
        a = 0;
        make(S_FALL, 1.5f, [&](float t) {
            float x = n();
            a += (x - a) * (.03f + .12f * sinf(PI * t / 1.5f));
            return a * 2 * sinf(PI * t / 1.5f) + S(70 + 60 * t, t) * .3f * sinf(PI * t / 1.5f);
        });
        a = 0;
        make(S_ORB, .28f,
             [&](float t) { return (S(t < .08f ? 784.0f : 1175.0f, t)) * expf(-fmodf(t, .08f) * 6) * expf(-t * 7); });
        make(S_BUY, .6f, [&](float t) {
            float f = t < .09f ? 523.0f : t < .18f ? 659.0f : t < .27f ? 784.0f : 1047.0f;
            return (S(f, t) + .3f * S(f * 2, t)) * expf(-tmax(0.0f, t - .27f) * 9);
        });
        make(S_NO, .2f, [&](float t) { return (S(150, t) > 0 ? 1 : -1) * expf(-t * 14) * .5f; });
        make(S_UI, .05f, [&](float t) { return S(660, t) * expf(-t * 70); });
        make(S_CLANG, .55f, [&](float t) {
            return n() * expf(-t * 130) +
                   (S(340, t) + .7f * S(911, t) + .5f * S(1533, t) + .3f * S(2470, t)) * .4f * expf(-t * 11) +
                   S(80, t) * expf(-t * 22);
        });
        a = b = 0;
        make(S_ROCKET, .8f, [&](float t) {
            float x = n();
            a += (x - a) * (.10f + .25f * expf(-t * 8));
            b += (a - b) * .03f;
            return (a - b) * 1.6f * tmin(1.0f, t * 40) * expf(-t * 4.5f) + S(110 - 50 * t, t) * expf(-t * 16);
        });
        a = b = 0;
        auto click = [&](float t, float t0, float f, float d) {
            t -= t0;
            return t < 0 ? 0.0f : (n() * .7f + S(f, t) * .6f) * expf(-t * d);
        };
        make(S_RELOAD, .95f, [&](float t) {
            return click(t, 0, 1500, 70) + click(t, .42f, 620, 50) * 1.3f + click(t, .72f, 1900, 80) + click(t, .82f, 1300, 60);
        });
        make(S_DRY, .06f, [&](float t) { return click(t, 0, 2600, 150); });
        make(S_LEVEL, 2.2f, [&](float t) {
            return (S(98, t) + .8f * S(147.2f, t) + .5f * S(196.5f, t) + .25f * S(589, t) * expf(-t * 4)) * expf(-t * 1.7f) *
                   tmin(1.0f, t * 50);
        });
        make(S_DEAD, 2.4f, [&](float t) {
            a += (n() - a) * .03f;
            return (S(110 - 22 * t, t) + .6f * S(131 - 26 * t, t)) * expf(-t * 1.6f) + a * 2 * expf(-t * 2);
        });
        a = 0;
        make(S_WARP, .7f, [&](float t) { return (S(180 + 90 * S(13, t), t) + n() * .2f) * sinf(PI * t / .7f); });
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
        float sp = speed, rl = reel, mv = musicVol * .62f;
        jungle.intensity = intensity;
        for (int i = 0; i < N; i++) {
            float x = n();
            sm += (sp - sm) * .0006f;
            gust += (n() * .5f + .5f - gust) * .00006f;
            float f = .006f + .010f * gust + .045f * sm;
            w1 += (x - w1) * f;
            w2 += (w1 - w2) * tmin(.9f, f * 1.7f);
            wind = (w2 * (1.1f - .35f * sm) + (x - w1) * .002f * sm * sm) * windVol;
            rs += (rl - rs) * .002f;
            rp += (70 + 150 * rs) / RATE;
            if (rp > 1) rp -= 1;
            float wh = rs * .05f * ((rp < .3f ? 1.0f : -.4f) + x * .3f);
            m[i * 2] = wind * .9f + wh;
            m[i * 2 + 1] = wind * .8f + wh;
            float ml = 0, mr = 0;
            if (mv > 0) jungle.render(ml, mr);
            m[i * 2] += ml * mv;
            m[i * 2 + 1] += mr * mv;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) {
            Voice& v = voices[k];
            const std::vector<float>& s = *v.s;
            int i = 0;
            if (v.delay > 0) {
                int d = tmin(v.delay, N);
                v.delay -= d;
                i = d;
            }
            bool done = false;
            for (; i < N; i++) {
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
    void reset() {
        speed = reel = 0;
        intensity = .1f;
        musicVol = .6f;
        windVol = .3f;
        sm = rs = rp = 0;
        w1 = w2 = wind = 0;
        gust = .4f;
        jungle.reset();
    }
    void init(float vol) {
        ok = false;
        volume = vol;
        quit = false;
        reset();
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
    void add(int id, float l, float rr, float lp, float rate, float delay) {
        if (!ok) return;
        Voice v;
        v.s = &snd[id];
        v.pos = 0;
        v.rate = rate;
        v.l = l;
        v.r = rr;
        v.lp = lp;
        v.zl = 0;
        v.delay = (int)(delay * RATE);
        EnterCriticalSection(&cs);
        if (voices.size() < 72) voices.push_back(v);
        LeaveCriticalSection(&cs);
    }
    void ui(int id, float g, float rate = 1) { add(id, g, g, 1, rate, 0); }
    // rel: source relative to the listener, right: listener's right, ref: distance at which it has dropped to half
    void at(int id, vec3 rel, vec3 right, float gain, float ref, float rate = 1) {
        float d = len(rel), g = gain * ref / (ref + d);
        if (g < 0.004f) return;
        float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.75f : 0;
        add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f,
            clampf(1.0f / (1.0f + d * 0.018f), 0.06f, 1), rate, 0);
    }
};

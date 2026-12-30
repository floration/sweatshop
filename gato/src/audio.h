// audio.h - every sound is synthesized. Effects are made at startup; purring, birds and wind live in the mixer thread (waveOut).
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
enum { S_STEP, S_STEP2, S_STEP3, S_WOOD, S_WOOD2, S_LAND, S_JUMP, S_SCRATCH, S_SCRATCH2, S_SWIPE, S_MEOW, S_MEOW2, S_MEOW3, S_HISS, S_EARS, S_LICK, S_YAWN, S_CLICK, S_BELL, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r; volatile float vol = .8f, purr = 0;
    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 500.0f) * tmin(1.0f, i / 12.0f) / pk; }
    struct Res { float a = 0, b = 0; float go(float x, float f, float q) { float w = 2 * PI * f / 44100.0f; a += w * (x - a * q - b); b += w * a; return a; } };   // one resonance, a band pass
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0; auto band = [&](float hi, float lo) { a += (n() - a) * hi; b += (a - b) * lo; return a - b; }; auto thud = [&](float t, float f, float d) { return t < 0 ? 0.0f : sinf(T * (f * t + f * .02f * (1 - expf(-t * 50)))) * expf(-t * d) * tmin(1.0f, t * 900); };
        // paws on painted wood: soft and small
        for (int i = 0; i < 3; i++) { a = b = 0; make(S_STEP + i, .09f, [&](float t) { return thud(t, 210 + i * 34.f, 75) + .25f * band(.25f, .05f) * expf(-t * 90); }); } for (int i = 0; i < 2; i++) { a = b = 0; make(S_WOOD + i, .13f, [&](float t) { return thud(t, 340 + i * 60.f, 60) + .4f * thud(t, 910 + i * 90.f, 95) + .15f * band(.4f, .1f) * expf(-t * 120); }); }
        a = b = 0; make(S_LAND, .2f, [&](float t) { return thud(t, 120, 32) + .5f * thud(t - .035f, 150, 40) + .25f * band(.2f, .04f) * expf(-t * 40); }); a = b = 0; make(S_JUMP, .16f, [&](float t) { return band(.18f, .03f) * sinf(PI * clampf(t / .16f, 0, 1)); });
        for (int k = 0; k < 2; k++) { Res q, q2; float g = 0; make(S_SCRATCH + k, .34f, [&](float t) { if (r.f() < .035f + .03f * sinf(t * 60)) g = r.f(.4f, 1); g *= .985f; float x = n() * g; return (q.go(x, 2600 + k * 350.f - t * 1800, .5f) + .6f * q2.go(x, 1100 + k * 160.f, .4f)) * sinf(PI * powf(t / .34f, .6f)); }); }
        { Res q; make(S_SWIPE, .17f, [&](float t) { return q.go(n(), 700 + 2600 * sinf(PI * t / .17f), .8f) * sinf(PI * t / .17f); }); }
        // a cat's voice: a buzz through a mouth that opens from ee to ah and closes to oo
        struct M { float len, f0, f1, f2, open; }; static const M MW[3] = { { .62f, 560, 760, 480, .42f }, { .48f, 640, 820, 600, .35f }, { .85f, 500, 700, 390, .50f } };
        for (int k = 0; k < 3; k++) { const M& m = MW[k]; Res f1, f2, f3; float ph = 0, sm = 0; make(S_MEOW + k, m.len, [&](float t) { float u = t / m.len, f = u < m.open ? lerpf(m.f0, m.f1, smooth(0, m.open, u)) : lerpf(m.f1, m.f2, smooth(m.open, 1, u)); f *= 1 + .012f * sinf(T * 6.5f * t) * u; ph += f / RATE; ph -= floorf(ph); sm += (n() - sm) * .3f; float src = powf(.5f + .5f * cosf(T * ph), 3) - .3125f + sm * .035f; float o = smooth(.02f, m.open, u) * (1 - .8f * smooth(m.open + .12f, 1, u)); float s = 1.0f * f1.go(src, lerpf(480, 1050, o), .22f) + .55f * f2.go(src, lerpf(2500, 1750, o), .16f) + .18f * f3.go(src, 3600, .15f); return s * smooth(0, .10f, u) * (1 - smooth(.72f, 1, u)); }); }
        { Res q, q2; make(S_HISS, .95f, [&](float t) { float u = t / .95f, x = n(); return (q.go(x, 4200 - 900 * u, .6f) + .5f * q2.go(x, 7200, .7f)) * smooth(0, .08f, u) * (1 - smooth(.45f, 1, u)) * (1 + .25f * sinf(T * 38 * t)); }); }
        a = b = 0; make(S_EARS, .07f, [&](float t) { return band(.22f, .05f) * expf(-t * 55) + .4f * thud(t, 160, 70); }); { Res q; make(S_LICK, .11f, [&](float t) { return q.go(n() * (r.f() < .4f ? 1 : .2f), 1500 + 1500 * t / .11f, .7f) * sinf(PI * t / .11f); }); }
        { Res q, q2; float ph = 0; make(S_YAWN, .9f, [&](float t) { float u = t / .9f, f = lerpf(620, 380, u); ph += f / RATE; float x = n() * .5f + .16f * sinf(T * ph) * smooth(.1f, .5f, u); return (q.go(x, 900 + 500 * sinf(PI * u), .5f) + .3f * q2.go(x, 2300, .5f)) * sinf(PI * powf(u, .8f)); }); }
        make(S_CLICK, .06f, [&](float t) { return thud(t, 520, 70) + .3f * thud(t, 1300, 120); }); make(S_BELL, .22f, [&](float t) { return (sinf(T * 4300 * t) + .6f * sinf(T * 6130 * t)) * expf(-t * 26); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    // ---- alive in the mixer
    float pv = 0, vv = 0, pt = 0, pl = 0, pp = 0, wl = 0, wl2 = 0, wa = 0; Res pr1, pr2; struct Bird { float t = 0, next = 2, f = 3000, pan = .5f, d = 1; int n = 0, kind = 0; double ph = 0; } bird[3]; Rng br;
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI; for (int i = 0; i < N; i++) {
            vv += (vol - vv) * .0005f; pv += (purr - pv) * .00006f; float L = 0, R = 0;
            if (pv > .002f) {   // about 25 pulses a second, a little lower on the way out
                pt += 1.0f / RATE; float c = fmodf(pt, 2.7f), in = c < 1.25f ? 1.f : 0.f, g = in > 0 ? sinf(PI * c / 1.25f) : .85f * sinf(PI * (c - 1.25f) / 1.45f); pp += (in > 0 ? 26.5f : 23.5f) / RATE; pp -= floorf(pp); float x = expf(-pp * 9) * (1 + .4f * (br.f() * 2 - 1)); pl += (x - pl) * .06f; float s = (pr1.go(pl, 150, .5f) + .5f * pr2.go(pl, 320, .5f)) * tmax(0.0f, g) * pv * .55f; L += s; R += s; }
            wa += 1.0f / RATE; float w = br.f() * 2 - 1; wl += (w - wl) * .02f; wl2 += (wl - wl2) * (.02f + .01f * sinf(wa * .31f)); L += wl2 * .05f * (1 + .6f * sinf(wa * .23f)); R += wl2 * .05f * (1 + .6f * sinf(wa * .19f + 1));
            for (Bird& b : bird) { b.t += 1.0f / RATE; if (b.t > b.next) { b.t = 0; if (b.n <= 0) { b.n = 2 + br.i(5); b.kind = br.i(3); b.f = br.f(2300, 4200); b.pan = br.f(); b.d = br.f(.25f, 1); b.next = br.f(3, 11); } else { b.n--; b.next = b.kind == 1 ? .11f : br.f(.14f, .24f); } } if (b.n > 0) { float len = b.kind == 1 ? .06f : .11f; if (b.t < len) { float u = b.t / len, f = b.f * (b.kind == 0 ? 1.25f - .4f * u : b.kind == 1 ? 1 + .15f * (b.n & 1) : .9f + .25f * sinf(PI * u)); b.ph += f / RATE; b.ph -= floor(b.ph); float s = sinf(T * (float)b.ph) * sinf(PI * u) * .016f * b.d; L += s * (1.2f - b.pan); R += s * (.2f + b.pan); } } }
            m[i * 2] = L; m[i * 2 + 1] = R; }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i] * vv * 1.3f; x = x / (1 + fabsf(x) * .35f); o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); r.s = 4242; br.s = 77; for (int i = 0; i < 3; i++) bird[i].next = 1.5f + i * 3; synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = .5f, float rate = 1) { if (!ok || gain < .004f) return; Voice v = { &snd[id], 0, rate, gain, gain }; EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs); }
};

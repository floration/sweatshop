// audio.h - every sound is synthesized. One short hit for each kind of material, played at a pitch and loudness that come from
// the size and speed of the real collision; the vacuum, the magnet, the scraper and the room run live in the mixer (waveOut).
#pragma once
#include <cmath>
#include "kinds.h"
#include <windows.h>
#include <mmsystem.h>
enum { S_TABLE = SN_N, S_TIN, S_CLICK, S_STEP, S_SCOOP, S_DONE, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r;
    volatile float vol = .8f, vac = 0, suck = 0, hum = 0, rub = 0;   // what runs right now, 0 to 1. suck: something is going through the nozzle
    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 300.0f) * tmin(1.0f, i / 6.0f) / pk; }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0; auto zero = [&]() { a = b = 0; }; auto band = [&](float hi, float lo) { a += (n() - a) * hi; b += (a - b) * lo; return a - b; };
        auto ring = [&](float t, std::initializer_list<float> f, float d, float grow) { if (t < 0) return 0.f; float s = 0, k = 1; for (float q : f) { s += sinf(T * q * t) * expf(-t * d * k) / k; k += grow; } return s; };
        zero(); make(SN_GRAIN, .030f, [&](float t) { return band(.9f, .35f) * expf(-t * 420) + .5f * ring(t, { 5200, 7900 }, 380, .5f); });
        zero(); make(SN_BEAN, .060f, [&](float t) { return band(.6f, .2f) * expf(-t * 260) + ring(t, { 2100, 3350, 5200 }, 150, .6f); });
        zero(); make(SN_PLASTIC, .090f, [&](float t) { return .7f * band(.7f, .2f) * expf(-t * 240) + ring(t, { 1480, 2310, 3620, 5130 }, 85, .45f); });
        zero(); make(SN_STONE, .080f, [&](float t) { return .6f * band(.8f, .3f) * expf(-t * 320) + ring(t, { 3100, 4720, 6900 }, 110, .5f); });
        zero(); make(SN_COIN, .55f, [&](float t) { return .5f * band(.9f, .4f) * expf(-t * 400) + ring(t, { 5210, 7480, 9930, 12600 }, 11, .55f) + .5f * ring(t, { 5245 }, 9, 0); });
        zero(); make(SN_TIN, .16f, [&](float t) { return .6f * band(.8f, .3f) * expf(-t * 260) + ring(t, { 2650, 4180, 6230, 8800 }, 42, .5f); });
        zero(); make(SN_STEEL, .28f, [&](float t) { return .5f * band(.9f, .4f) * expf(-t * 420) + ring(t, { 6400, 8900, 12100 }, 26, .6f); });
        zero(); make(SN_BEAD, .060f, [&](float t) { return .5f * band(.8f, .3f) * expf(-t * 330) + ring(t, { 2900, 4450, 6700 }, 130, .5f); });
        zero(); make(SN_GLASS, .14f, [&](float t) { return .35f * band(.9f, .4f) * expf(-t * 500) + ring(t, { 4350, 6100, 8800 }, 55, .5f); });
        zero(); make(S_TABLE, .12f, [&](float t) { return band(.20f, .03f) * 1.4f * expf(-t * 90) + ring(t, { 190, 310, 540 }, 48, .6f); });
        zero(); make(S_TIN, .30f, [&](float t) { return .5f * band(.5f, .1f) * expf(-t * 110) + ring(t, { 640, 1130, 1790, 2640 }, 22, .4f); });
        make(S_CLICK, .05f, [&](float t) { return ring(t, { 1300, 2400 }, 130, .6f); }); zero(); make(S_STEP, .16f, [&](float t) { return band(.16f, .03f) * expf(-t * 45) + .6f * ring(t, { 92, 140 }, 40, .5f); });
        zero(); make(S_SCOOP, .50f, [&](float t) { float u = t / .5f; return band(.7f, .12f) * sinf(PI * powf(u, .7f)) * (.45f + .55f * r.f()); });
        make(S_DONE, 1.6f, [&](float t) { float s = 0; static const float F[4] = { 523.25f, 659.25f, 783.99f, 1046.5f }; for (int i = 0; i < 4; i++) { float u = t - i * .11f; if (u > 0) s += (sinf(T * F[i] * u) + .25f * sinf(T * 2.76f * F[i] * u) * expf(-u * 9)) * expf(-u * 3.2f); } return s; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    float g[4] = {}, p1 = 0, p2 = 0, p3 = 0, l1 = 0, l2 = 0, l3 = 0, l4 = 0, l5 = 0, l6 = 0, crk = 0, ge = 0, gl = 0, p4 = 0, p5 = 0, l7 = 0; volatile float eng = 0, load = 0;   // eng: the excavator's diesel runs; load: how hard its hydraulics work
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI, want[4] = { vac, suck, hum, rub };
        for (int i = 0; i < N; i++) {
            g[0] += (want[0] - g[0]) * .00018f; for (int k = 1; k < 4; k++) g[k] += (want[k] - g[k]) * .0012f; float w = n(), x = 0; l1 += (w - l1) * .012f; x += l1 * .05f; p3 += 100.f / RATE; p3 -= floorf(p3); x += (sinf(T * p3) + .4f * sinf(3 * T * p3)) * .0022f;   // the room, the tubes
            if (g[0] > .002f) { p1 += (210 + 260 * g[0] - 50 * g[1]) / RATE; p1 -= floorf(p1); l2 += (w - l2) * .22f; l3 += (l2 - l3) * .05f; x += g[0] * (.030f * sinf(T * p1) + .016f * sinf(T * 2 * p1) + .008f * sinf(T * 7 * p1) + (l2 - l3) * .14f); if (r.f() < .004f * g[1]) crk = 1; crk *= .992f; x += crk * n() * .10f; }
            if (g[2] > .002f) { p2 += 60.f / RATE; p2 -= floorf(p2); x += g[2] * (sinf(T * 2 * p2) + .5f * sinf(T * 4 * p2) + .25f * sinf(T * 6 * p2)) * .030f; }
            if (g[3] > .002f) { l4 += (w - l4) * .45f; l5 += (l4 - l5) * .12f; x += (l4 - l5) * g[3] * .12f; }
            ge += (eng - ge) * .0003f; gl += (load - gl) * .0010f; if (ge > .002f) { p4 += (27 + 15 * gl) / RATE; p4 -= floorf(p4); const float s = powf(1 - p4, 5); l7 += (w * (.3f + s) - l7) * .06f; p5 += (330 + 240 * gl) / RATE; p5 -= floorf(p5); x += ge * ((s - .17f) * .075f + sinf(T * 2 * p4) * .020f + l7 * .55f + gl * (.007f * sinf(T * p5) + .004f * sinf(T * 2.02f * p5))); }
            x *= vol; m[i * 2] = x; m[i * 2 + 1] = x;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float f = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * f) * vol; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * .5f) * 1.3f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); r.s = 4242; synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    bool check() { InitializeCriticalSection(&cs); r.s = 4242; synth(); for (int i = 0; i < S_COUNT; i++) { float e = 0; for (float x : snd[i]) { if (!(fabsf(x) <= 1.01f)) return false; e += x * x; } if (e < .5f) { LOG("   sound %d is silent", i); return false; } } vac = suck = hum = rub = 1; eng = 1; load = 1; long hot = 0; for (int i = 0; i < 300; i++) { mix(buf[0]); for (int k = 0; k < N * 2; k++) hot += abs(buf[0][k]) > 30900; } vac = suck = hum = rub = 0; eng = 0; load = 0; return hot < 300; }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = .5f, float rate = 1, float pan = 0) { if (!ok || id < 0 || gain < .003f) return; Voice v = { &snd[id], 0, rate, gain * (1 - tmax(0.0f, pan)), gain * (1 + tmin(0.0f, pan)) }; EnterCriticalSection(&cs); if (voices.size() < 90) voices.push_back(v); LeaveCriticalSection(&cs); }
};

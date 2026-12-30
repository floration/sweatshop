// audio.h - every sound is made at start-up from sines and noise; the mixer runs in its own thread (waveOut). Under it all, the hum of a town at night.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
enum { S_CLICK, S_STEP, S_STEP2, S_CRATE, S_SLIDE, S_THUD, S_NO, S_SET, S_DOOR, S_BEAM, S_TICK, S_HISS, S_SNIP, S_RING1, S_PHONE, S_PICKUP, S_WIN, S_LIGHTS, S_CARPASS, S_ELEV, S_PAPER, S_STAMP, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r; float car = 8, h1 = 0, h2 = 0; double ph = 0;
    volatile float vol = .7f;
    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 12.0f) / pk; }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0; auto band = [&](float hi, float lo) { a += (n() - a) * hi; b += (a - b) * lo; return a - b; }; auto zero = [&]() { a = b = 0; };
        auto thud = [&](float t, float f, float d) { return t < 0 ? 0.0f : sinf(T * (f * t + f * .03f * (1 - expf(-t * 40)))) * expf(-t * d) * tmin(1.0f, t * 700); }; auto bell = [&](float t, float f, float d) { return t < 0 ? 0.0f : (sinf(T * f * t) + .5f * sinf(T * f * 2.01f * t) * expf(-t * d) + .25f * sinf(T * f * 3.02f * t) * expf(-t * d * 2)) * expf(-t * d) * tmin(1.0f, t * 900); };
        make(S_CLICK, .06f, [&](float t) { return thud(t, 640, 80) + .3f * thud(t, 1700, 120); }); zero(); make(S_STEP, .13f, [&](float t) { return thud(t, 115, 45) + band(.40f, .08f) * .8f * expf(-t * 50); }); zero(); make(S_STEP2, .13f, [&](float t) { return thud(t, 101, 42) + band(.36f, .08f) * .7f * expf(-t * 45); });
        zero(); make(S_CRATE, .30f, [&](float t) { float g = .5f + .5f * sinf(t * 210 + 3 * sinf(t * 37)); return band(.30f, .05f) * g * sinf(PI * clampf(t / .30f, 0, 1)) * 2 + .5f * thud(t, 92, 18); }); zero(); make(S_SLIDE, .55f, [&](float t) { float u = t / .55f; return band(.55f, .20f) * powf(sinf(PI * powf(u, .5f)), 1.5f) + .10f * sinf(T * (900 + 300 * u) * t) * sinf(PI * u) * .4f; });
        zero(); make(S_THUD, .22f, [&](float t) { return thud(t, 88, 20) + band(.25f, .06f) * .5f * expf(-t * 40); }); make(S_NO, .16f, [&](float t) { return thud(t, 160, 26) + .4f * thud(t, 244, 34); }); make(S_SET, .5f, [&](float t) { return bell(t, 523.3f, 9) + .8f * bell(t - .07f, 784, 8) + .4f * thud(t, 100, 26); });
        zero(); make(S_DOOR, .34f, [&](float t) { return band(.22f, .05f) * sinf(PI * t / .34f) * .8f + .8f * thud(t - .22f, 78, 24) + .12f * sinf(T * 118 * t) * sinf(PI * t / .34f); }); make(S_BEAM, .20f, [&](float t) { return (sinf(T * 880 * t) + .5f * sinf(T * 1330 * t)) * expf(-t * 22); }); make(S_TICK, .07f, [&](float t) { return thud(t, 980, 75) + .4f * thud(t, 2100, 120); });
        zero(); make(S_HISS, .42f, [&](float t) { return band(.85f, .45f) * powf(1 - t / .42f, 1.5f) * tmin(1.0f, t * 60) + .3f * thud(t, 210, 40); }); make(S_SNIP, .12f, [&](float t) { return thud(t, 1500, 60) + .8f * thud(t - .035f, 2100, 70); }); make(S_RING1, .8f, [&](float t) { return bell(t, 1046.5f, 6) + .6f * bell(t - .05f, 1318.5f, 6); });
        make(S_PHONE, 1.15f, [&](float t) { float g = t < 1.0f ? 1 : expf(-(t - 1.0f) * 30), k = .55f + .45f * sinf(T * 21 * t); return (sinf(T * 1210 * t) + .8f * sinf(T * 1525 * t) + .3f * sinf(T * 3050 * t)) * g * k * k * tmin(1.0f, t * 60); }); zero(); make(S_PICKUP, .25f, [&](float t) { return thud(t, 420, 45) + .7f * thud(t - .09f, 300, 40) + band(.5f, .2f) * .25f * expf(-t * 18); });
        make(S_WIN, 2.0f, [&](float t) { static const float f[5] = { 392, 493.9f, 587.3f, 739.99f, 880 }, at[5] = { 0, .14f, .28f, .42f, .60f }; float s = 0; for (int i = 0; i < 5; i++) s += bell(t - at[i], f[i], i == 4 ? 2.2f : 4); return s; }); make(S_LIGHTS, 1.2f, [&](float t) { float s = 0; for (int i = 0; i < 9; i++) s += thud(t - i * .085f - .01f * (i * 7 % 3), 700.f + i * 37 % 300, 60) * (1 - i * .06f); return s + .05f * sinf(T * 100 * t) * sinf(PI * t / 1.2f); });
        zero(); make(S_CARPASS, 4.5f, [&](float t) { float u = t / 4.5f, e = powf(sinf(PI * u), 3); return (band(.10f + .06f * e, .015f) * 1.4f + .10f * sinf(T * (62 - 10 * u) * t)) * e; }); make(S_ELEV, 2.4f, [&](float t) { return bell(t, 659.3f, 2.4f) + .8f * bell(t - .45f, 523.3f, 2.0f) + .12f * sinf(T * 55 * t) * sinf(PI * t / 2.4f); });
        zero(); make(S_PAPER, .24f, [&](float t) { const float u = t / .24f; return band(.75f, .30f) * powf(sinf(PI * powf(u, .6f)), 2) * (.6f + .4f * sinf(t * 160 + 4 * sinf(t * 47))); }); zero(); make(S_STAMP, .26f, [&](float t) { return thud(t, 74, 22) + .5f * thud(t, 190, 45) + band(.45f, .10f) * .6f * expf(-t * 70) + .22f * thud(t - .11f, 320, 60); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mix(short* o) {
        static float m[N * 2]; EnterCriticalSection(&cs); for (int i = 0; i < N; i++) { h1 += (n() - h1) * .012f; h2 += (h1 - h2) * .004f; ph += 1.0 / RATE; float hum = (h1 - h2) * .10f + .0045f * (float)sin(6.283185 * 100 * ph) + .0025f * (float)sin(6.283185 * 150.2 * ph); m[i * 2] = m[i * 2 + 1] = hum * vol; } if (ph > 3600) ph -= 3600; car -= N / (float)RATE; if (car < 0) { car = r.f(9, 26); float g = r.f(.03f, .08f), p = r.f(-.8f, .8f); voices.push_back({ &snd[S_CARPASS], 0, r.f(.85f, 1.15f), g * (1 - tmax(0.0f, p)), g * (1 + tmin(0.0f, p)) }); }
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * vol; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * .4f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); r.s = 4242; synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = .5f, float rate = 1) { if (!ok || id < 0 || gain < .004f) return; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back({ &snd[id], 0, rate, gain, gain }); LeaveCriticalSection(&cs); }
};

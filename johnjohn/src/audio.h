// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_BEAT, S_SQUELCH, S_BREAK, S_PLACE, S_POP, S_CHEW, S_BIRTH, S_CRAFT, S_STEP, S_SPLASH, S_UI, S_GURGLE, S_DENY, S_WIN, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false;
    u32 r = 4242; float d1 = 0, d2 = 0, dph = 0; volatile float drone = 1, under = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; }
    }
    void synth() {
        float a = 0, b = 0, c = 0;
        make(S_BEAT, 0.7f, [&](float t) {   // lub-dub
            auto thump = [&](float t0, float f, float g) { float u = t - t0; if (u < 0) return 0.0f; return sinf(2 * PI * f * u * (1 - u * 0.6f)) * expf(-u * 16) * g * tmin(1.0f, u * 300); };
            a += (n() - a) * 0.02f; return thump(0, 52, 1.0f) + thump(0.24f, 44, 0.7f) + a * expf(-t * 8) * 0.8f; });
        a = b = 0; make(S_SQUELCH, 0.25f, [&](float t) { float x = n(); a += (x - a) * (0.08f + 0.2f * sinf(t * 90)); b += (a - b) * 0.1f; return (a - b * 0.5f) * expf(-t * 14) + sinf(2 * PI * (180 - 400 * t) * t) * expf(-t * 25) * 0.4f; });
        a = b = 0; make(S_BREAK, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.15f; b += (x - b) * 0.03f; return a * expf(-t * 12) * 1.2f + b * expf(-t * 6) * 2.5f + sinf(2 * PI * 90 * t * (1 - t)) * expf(-t * 14) * 0.6f; });
        a = 0; make(S_PLACE, 0.2f, [&](float t) { a += (n() - a) * 0.1f; return a * expf(-t * 30) * 2 + sinf(2 * PI * 120 * t) * expf(-t * 35); });
        make(S_POP, 0.12f, [&](float t) { return sinf(2 * PI * (500 + 1600 * t) * t) * expf(-t * 40); });
        a = b = 0; make(S_CHEW, 0.18f, [&](float t) { float x = n(); a += (x - a) * 0.3f; b *= 0.995f; if (rnd01(r) < 0.003f) b = 1; return (x - a) * 0.5f * expf(-t * 20) + a * b * 0.8f + sinf(2 * PI * 140 * t) * expf(-t * 30) * 0.5f; });
        a = b = 0; make(S_BIRTH, 1.6f, [&](float t) { float x = n(); a += (x - a) * (0.02f + 0.05f * sinf(t * 7)); b += (a - b) * 0.05f; float gl = sinf(2 * PI * (90 + 60 * sinf(t * 9)) * t); return (a * 3 + gl * 0.5f) * sinf(PI * t / 1.6f) + b * 2; });
        make(S_CRAFT, 0.5f, [&](float t) { a += (n() - a) * 0.05f; return (sinf(2 * PI * 330 * t) * 0.4f + sinf(2 * PI * 495 * t) * 0.3f) * expf(-t * 7) + a * expf(-t * 10) * 2; });
        a = b = 0; make(S_STEP, 0.16f, [&](float t) { float x = n(); a += (x - a) * 0.12f; b += (a - b) * 0.05f; return (a - b) * expf(-t * 30) + sinf(2 * PI * 70 * t) * expf(-t * 40) * 0.3f; });
        a = b = 0; make(S_SPLASH, 0.6f, [&](float t) { float x = n(); a += (x - a) * 0.4f; b += (x - b) * 0.05f; return (x - a) * expf(-t * 8) * 0.8f + b * expf(-t * 5) * 2; });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 520 * t) * expf(-t * 60); });
        a = b = 0; make(S_GURGLE, 0.9f, [&](float t) { float x = n(); a += (x - a) * 0.03f; float bub = sinf(2 * PI * (200 + 150 * sinf(t * 23)) * t) * (sinf(t * 31) > 0.3f ? 1 : 0); return a * 3 + bub * 0.3f; });
        make(S_DENY, 0.2f, [&](float t) { return sinf(2 * PI * 110 * t) * (sinf(2 * PI * 9 * t) > 0 ? 1 : 0.4f) * expf(-t * 8); });
        make(S_WIN, 4.0f, [&](float t) { float s = 0; float f[4] = { 110, 164.8f, 220, 277.2f }; for (int i = 0; i < 4; i++) s += sinf(2 * PI * f[i] * t + sinf(t * 3 + i)) * tmin(1.0f, t * 2) * expf(-t * 0.6f); return s; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2];
        for (int i = 0; i < N; i++) {   // a low wet drone: the body's insides at work
            float x = n(); d1 += (x - d1) * 0.004f; d2 += (d1 - d2) * 0.01f; dph += 1.0f / RATE;
            float s = (d1 * 0.5f + sinf(2 * PI * 38 * dph) * 0.03f * (0.6f + 0.4f * sinf(dph * 0.7f))) * drone;
            float u = under > 0 ? d2 * 2.0f * under : 0; m[i * 2] = s + u; m[i * 2 + 1] = s * 0.9f + u;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i] * 0.8f; x = x / (1 + fabsf(x) * 0.6f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        InitializeCriticalSection(&cs); synth();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float rate) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) {
        float d = len(rel), g = gain * 6.0f / (6.0f + d * d * 0.15f); if (g < 0.01f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.7f : 0;
        add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate * (0.94f + rnd() * 0.12f));
    }
};

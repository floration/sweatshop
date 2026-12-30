// audio.h - every sound is synthesised, played through waveOut. A low hum that turns sour the longer you are looked at.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { SN_STEP, SN_TURN, SN_SLIP, SN_SEEN, SN_NODE, SN_WIN, SN_DEAD, SN_TICK, SN_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { int id; double pos, rate; float g; };
    std::vector<float> snd[SN_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 4242;
    volatile float hum = 0, expo = 0, trace = 0, vol = 0.8f; float hs = 0, es = 0, ts = 0, lp = 0; double ph[6] = {};
    float n() { return (rnd32(r) >> 8) * (2.0f / 16777216.0f) - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < s.size(); i++) { s[i] = f(i / (float)RATE); pk = tmax(pk, fabsf(s[i])); } for (size_t i = 0, m = s.size(); i < m; i++) s[i] *= tmin(1.0f, (m - i) / 500.0f) * tmin(1.0f, i / 20.0f) / pk; }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0; auto bell = [&](float t, float f, float d) { return t < 0 ? 0.0f : (sinf(T * f * t) + 0.4f * sinf(T * f * 2.01f * t) * expf(-t * 6) + 0.2f * sinf(T * f * 5.1f * t) * expf(-t * 20)) * expf(-t * d) * tmin(1.0f, t * 400); };
        make(SN_STEP, 0.05f, [&](float t) { a += (n() - a) * 0.25f; return a * expf(-t * 130); });
        a = 0; make(SN_TURN, 0.12f, [&](float t) { a += (n() - a) * 0.4f; b += (a - b) * 0.08f; return (a - b) * sinf(PI * t / 0.12f); });
        a = b = 0; make(SN_SLIP, 0.32f, [&](float t) { a += (n() - a) * (0.7f * expf(-t * 9)); b += (a - b) * 0.05f; return (a - b) * expf(-t * 9) + 0.5f * sinf(T * (520 * t - 640 * t * t)) * expf(-t * 11); });
        make(SN_SEEN, 0.45f, [&](float t) { return (sinf(T * 932 * t) + sinf(T * 987 * t) + 0.5f * sinf(T * 1397 * t)) * expf(-t * 9); });
        make(SN_NODE, 1.1f, [&](float t) { return bell(t, 587.3f, 5) + bell(t - 0.07f, 880, 4) + 0.6f * bell(t - 0.14f, 1174.7f, 4); });
        make(SN_WIN, 3.0f, [&](float t) { static const float f[6] = { 146.8f, 293.7f, 440, 587.3f, 740, 1108.7f }; float s = 0; for (int i = 0; i < 6; i++) s += bell(t - 0.11f * i, f[i], 1.5f); return s; });
        a = 0; make(SN_DEAD, 1.6f, [&](float t) { a += (n() - a) * (0.05f + 0.6f * expf(-t * 5)); float s = 0; for (int i = 0; i < 5; i++) s += sinf(T * (95 + 37 * i) * t * (1 + 0.6f * expf(-t * 6))); return tanhf(s * 0.8f + a * 3) * expf(-t * 2.4f); });
        make(SN_TICK, 0.04f, [&](float t) { return sinf(T * 1480 * t) * expf(-t * 110); });
    }
    static DWORD WINAPI thread(LPVOID p) { Audio& a = *(Audio*)p; while (!a.quit) { WaitForSingleObject(a.ev, 50); for (int i = 0; i < BUFS && !a.quit; i++) if (a.hdr[i].dwFlags & WHDR_DONE) { a.mix(a.buf[i]); a.hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(a.dev, &a.hdr[i], sizeof(WAVEHDR)); } } return 0; }
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI; auto osc = [&](int i, float f) { ph[i] += f / RATE; ph[i] -= floor(ph[i]); return (float)ph[i]; };
        for (int i = 0; i < N; i++) {
            hs += (hum - hs) * 0.0002f; es += (expo - es) * 0.0008f; ts += (trace - ts) * 0.002f;
            float a = osc(0, 55), b = osc(1, 55.31f + 3.2f * es), c = osc(2, 82.4f + 4 * es), saw = (a + b + c) * 2 - 3; lp += (saw - lp) * (0.012f + 0.16f * es * es); float s = lp * (0.10f + 0.10f * es) * hs;
            float w = osc(3, 7 + 9 * es); s += sinf(T * osc(4, 698 + 120 * es)) * (0.5f + 0.5f * sinf(T * w)) * es * es * 0.10f; float d = osc(5, 220 + 440 * ts); s += (sinf(T * d) + 0.3f * sinf(2 * T * d)) * 0.07f * tmin(1.0f, ts * 12); m[i * 2] = m[i * 2 + 1] = s;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = snd[v.id]; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float f = (float)(v.pos - p), x = lerpf(s[p], s[p + 1], f) * v.g; m[i * 2] += x; m[i * 2 + 1] += x; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.4f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); memset(buf, 0, sizeof buf); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = 0.5f, float rate = 1) { if (!ok) return; Voice v = { id, 0, rate, gain }; EnterCriticalSection(&cs); if (voices.size() < 24) voices.push_back(v); LeaveCriticalSection(&cs); }
};

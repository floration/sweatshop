// audio.h - every sound is synthesised, played through waveOut. A low hum that turns sour the longer you are looked at.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { SN_STEP, SN_TURN, SN_SLIP, SN_SEEN, SN_NODE, SN_WIN, SN_DEAD, SN_TICK, SN_FLAP, SN_PLACE, SN_WIND, SN_CUT, SN_PAW, SN_MRR, SN_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { int id; double pos, rate; float g; };
    std::vector<float> snd[SN_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 4242;
    volatile float hum = 0, expo = 0, trace = 0, vol = 0.8f, breath = 0; volatile int world = 0; float hs = 0, es = 0, ts = 0, lp = 0, ws[3] = { 1, 0, 0 }, wl = 0, wm = 0, bs = 0; double ph[12] = {};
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
        // paper: flapping, being pressed into place, wind, scissors; then a paw on cardboard and a cat that is not amused
        a = b = 0; make(SN_FLAP, 0.4f, [&](float t) { a += (n() - a) * 0.35f; b += (a - b) * 0.06f; return (a - b) * powf(fabsf(sinf(T * 11 * t)), 3) * expf(-t * 7); });
        a = 0; make(SN_PLACE, 0.9f, [&](float t) { a += (n() - a) * 0.3f; return 1.5f * a * expf(-t * 40) + sinf(T * 120 * t) * expf(-t * 22) + 0.35f * bell(t - 0.05f, 659.3f, 6) + 0.35f * bell(t - 0.13f, 987.8f, 5); });
        a = b = 0; make(SN_WIND, 1.2f, [&](float t) { float f = 0.05f + 0.18f * sinf(PI * t / 1.2f); a += (n() - a) * f; b += (a - b) * 0.02f; return (a - b) * sinf(PI * t / 1.2f); });
        a = b = 0; make(SN_CUT, 0.34f, [&](float t) { float u = fmodf(t, 0.17f); a += (n() - a) * 0.8f; b += (a - b) * 0.3f; return (a - b) * (u < 0.10f ? u * 10 : 0.0f) + sinf(T * 3100 * t) * expf(-fabsf(u - 0.10f) * 220) * 0.5f; });
        a = b = 0; make(SN_PAW, 0.5f, [&](float t) { a += (n() - a) * 0.3f; b += (a - b) * 0.04f; return (a - b) * smooth(0, 0.22f, t) * expf(-tmax(0.0f, t - 0.24f) * 16) + (t > 0.24f ? sinf(T * 90 * (t - 0.24f)) * expf(-(t - 0.24f) * 25) : 0.0f); });
        make(SN_MRR, 0.42f, [&](float t) { float f = 330 + 190 * sinf(PI * t / 0.5f), s = 0; for (int i = 1; i < 7; i++) s += sinf(T * f * i * t) / i * (i == 2 || i == 3 ? 1.5f : 0.6f); return s * sinf(PI * t / 0.42f) * (0.6f + 0.4f * sinf(T * 26 * t)); });
    }
    static DWORD WINAPI thread(LPVOID p) { Audio& a = *(Audio*)p; while (!a.quit) { WaitForSingleObject(a.ev, 50); for (int i = 0; i < BUFS && !a.quit; i++) if (a.hdr[i].dwFlags & WHDR_DONE) { a.mix(a.buf[i]); a.hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(a.dev, &a.hdr[i], sizeof(WAVEHDR)); } } return 0; }
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI; auto osc = [&](int i, float f) { ph[i] += f / RATE; ph[i] -= floor(ph[i]); return (float)ph[i]; };
        for (int i = 0; i < N; i++) {
            hs += (hum - hs) * 0.0002f; es += (expo - es) * 0.0008f; ts += (trace - ts) * 0.002f;
            float a = osc(0, 55), b = osc(1, 55.31f + 3.2f * es), c = osc(2, 82.4f + 4 * es), saw = (a + b + c) * 2 - 3; lp += (saw - lp) * (0.012f + 0.16f * es * es); float s = lp * (0.10f + 0.10f * es) * hs;
            float w = osc(3, 7 + 9 * es); s += sinf(T * osc(4, 698 + 120 * es)) * (0.5f + 0.5f * sinf(T * w)) * es * es * 0.10f; float d = osc(5, 220 + 440 * ts); s += (sinf(T * d) + 0.3f * sinf(2 * T * d)) * 0.07f * tmin(1.0f, ts * 12); s *= ws[0]; for (int w3 = 0; w3 < 3; w3++) ws[w3] += ((w3 == world ? 1.0f : 0.0f) - ws[w3]) * 0.0002f; float x = n();
            // the desert: warm wind, and a wobbling whistle for the beam
            if (ws[1] > 0.001f) { float g = 0.5f + 0.5f * sinf(T * osc(6, 0.13f)); wl += (x - wl) * (0.010f + 0.02f * g); s += ws[1] * hs * (wl * (0.5f + 0.5f * g) + sinf(T * osc(7, 392 + 14 * sinf(T * osc(8, 5.5f)) + 180 * ts)) * 0.09f * ts); }
            // the table: the cat purrs with its breath, the pen scratches
            if (ws[2] > 0.001f) { bs += (breath - bs) * 0.001f; float p = osc(9, 24 + 3 * bs), pulse = expf(-p * 5); wm += (x - wm) * 0.05f; s += ws[2] * hs * (wm * pulse * (0.9f + 0.6f * bs) * (1 - tmin(1.0f, es)) + (x - wm) * 0.05f * ts * (0.6f + 0.4f * sinf(T * osc(10, 17)))); } m[i * 2] = m[i * 2 + 1] = s;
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

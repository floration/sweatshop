// audio.h - every sound is made at startup; the rolling ball and the wind are made live from numbers the game sets each frame.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_TOUCH, S_KICK, S_TURF, S_HARD, S_WOOD, S_POST, S_NET, S_SOFT, S_STEP, S_UI, S_CAN, S_PAGE, S_SPLASH, S_GLASS, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok = false; volatile float volume, rollK, rollHi, windK; u32 r; float w1, w2, w3, r1, r2, r3 = 0, rk, wk;

    float n() { return rnd01(r) * 2 - 1; }
    template<class T> void make(int id, float secs, T f) { snd[id].resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < snd[id].size(); i++) { snd[id][i] = f(i / (float)RATE); pk = tmax(pk, fabsf(snd[id][i])); } size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) snd[id][i] *= tmin(1.0f, (m - i) / 300.0f) / pk; }
    // an inflated ball being hit: a low note that drops as the casing springs back, the ring of the air inside, and a slap of noise
    void thump(int id, float secs, float lo, float hi, float ring, float slap, float cut, float dec) { float a = 0, ph = 0; make(id, secs, [&](float t) { float f = lo + (hi - lo) * expf(-t * 45); ph += f / RATE; a += (n() - a) * cut; return sinf(2 * PI * ph) * expf(-t * dec) + ring * sinf(2 * PI * 915 * t) * expf(-t * 38) + slap * a * expf(-t * 85); }); }
    void synth() {
        r = 991; thump(S_TOUCH, 0.16f, 95, 210, 0.10f, 1.4f, 0.22f, 34); thump(S_KICK, 0.30f, 62, 240, 0.16f, 2.6f, 0.40f, 20); thump(S_TURF, 0.18f, 74, 150, 0.05f, 1.9f, 0.10f, 30); thump(S_HARD, 0.24f, 120, 300, 0.34f, 1.6f, 0.45f, 26); thump(S_WOOD, 0.24f, 135, 260, 0.12f, 1.2f, 0.20f, 28); thump(S_SOFT, 0.20f, 55, 95, 0, 2.6f, 0.05f, 30); thump(S_STEP, 0.09f, 60, 90, 0, 2.2f, 0.10f, 60);
        const float M[5] = { 412, 1093, 2127, 3398, 4810 }; make(S_POST, 1.1f, [&](float t) { float s = 0; for (int k = 0; k < 5; k++) s += sinf(2 * PI * M[k] * t) * expf(-t * (3.5f + k * 3)) / (1 + k * 0.7f); return s + n() * expf(-t * 160); });
        float a = 0, b = 0; make(S_NET, 0.5f, [&](float t) { a += (n() - a) * 0.5f; b += (a - b) * 0.08f; return (a - b) * smooth(0, 0.03f, t) * expf(-t * 9); });
        make(S_UI, 0.05f, [&](float t) { return sinf(2 * PI * 620 * t) * expf(-t * 70); });
        const float K[5] = { 1240, 2310, 3170, 4650, 6230 }; make(S_CAN, 0.28f, [&](float t) { float s = 0; for (int k = 0; k < 5; k++) s += sinf(2 * PI * K[k] * t) * expf(-t * (22 + k * 9)) / (1 + k * 0.4f); return s + 0.8f * n() * expf(-t * 120); });      // thin sheet metal
        a = b = 0; make(S_PAGE, 0.34f, [&](float t) { a += (n() - a) * 0.75f; b += (a - b) * 0.25f; return (a - b) * smooth(0, 0.10f, t) * smooth(0.34f, 0.16f, t) * (0.6f + 0.4f * sinf(t * 190)); });
        a = b = 0; make(S_SPLASH, 0.60f, [&](float t) { a += (n() - a) * 0.35f; b += (a - b) * 0.05f; float g = 0; for (int k = 0; k < 7; k++) { float u = t - 0.05f * k - 0.02f * (k & 1); if (u > 0) g += sinf(2 * PI * (520 + 130 * (k * 3 % 5) + 900 * u) * u) * expf(-u * 48) * 0.35f; } return (a - b) * expf(-t * 11) * smooth(0, 0.01f, t) + g; });
        // a window: the crack, then the pieces, each a short high ring, most of them right away and a few late ones on the ground
        struct Bit { float t, f, a, d; } bit[42]; for (int i = 0; i < 42; i++) { const float u = rnd01(r); bit[i] = { u * u * u * 0.85f, 1900 + 5200 * rnd01(r), 0.10f + 0.35f * rnd01(r) * (1 - 0.6f * u), 26 + 60 * rnd01(r) }; } a = 0;
        make(S_GLASS, 1.15f, [&](float t) { const float x = n(); a += (x - a) * 0.3f; float s = (x - a) * (0.9f * expf(-t * 55) + 0.16f * expf(-t * 9)) + 0.5f * sinf(2 * PI * 170 * t) * expf(-t * 40); for (const Bit& b : bit) if (t > b.t) { const float u = t - b.t; if (u < 0.25f) s += b.a * expf(-u * b.d) * (sinf(2 * PI * b.f * u) + 0.5f * sinf(2 * PI * b.f * 1.71f * u)); } return s; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    float a1 = 0, a2 = 0, ak = 0, drip = 0, dripF = 0, dripT = 0; volatile float rainK = 0;      // steady rain: a soft hiss, and single drops in it
    float rain(float x) { ak += (rainK - ak) * 0.0001f; if (ak < 1e-4f) return 0; a1 += (x - a1) * 0.35f; a2 += (a1 - a2) * 0.05f; if (rnd01(r) < 0.0009f) { drip = 0.3f + 0.7f * rnd01(r); dripF = 700 + 1500 * rnd01(r); dripT = 0; } drip *= 0.9965f; dripT += 1.0f / RATE; return ak * ((a1 - a2) * 0.045f + drip * sinf(2 * PI * dripF * dripT) * 0.012f); }
    void mixInto(short* o) {
        static float m[N * 2]; float hi = rollHi;
        for (int i = 0; i < N; i++) { rk += (rollK - rk) * 0.001f; wk += (windK - wk) * 0.0005f; float x = n(); const float c = 0.02f + 0.14f * hi; r1 += (x - r1) * c; r3 += (r1 - r3) * c; r2 += (r3 - r2) * 0.012f; w1 += (x - w1) * 0.03f; w2 += (w1 - w2) * 0.03f; float s = (r3 - r2) * rk * 0.34f + w2 * wk * 0.9f + rain(x); m[i * 2] = m[i * 2 + 1] = s; }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate * pace; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    float pace = 1; void silent(float vol) { volume = vol; quit = false; rollK = rollHi = windK = 0; w1 = w2 = w3 = r1 = r2 = rk = wk = 0; InitializeCriticalSection(&cs); synth(); ok = true; }      // no device: whoever wants the sound calls mixInto. Only for the film, which also slows it down
    void init(float vol) {
        volume = vol; quit = false; rollK = rollHi = windK = 0; w1 = w2 = w3 = r1 = r2 = rk = wk = 0; InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g, float rate = 1, float pan = 0) { play(snd[id], g, rate, pan); }
    void play(const std::vector<float>& s, float g, float rate, float pan) { if (!ok || g < 0.01f) return; Voice v = { &s, 0, rate, g * tmin(1.0f, 1 - pan), g * tmin(1.0f, 1 + pan) }; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};

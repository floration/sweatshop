// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_SQUELCH, S_CRUNCH, S_ROAR, S_SCREAM, S_CLANG, S_WHOOSH, S_THUNK, S_CRASH, S_SKULL, S_DEPOSIT, S_STEP, S_CHOMP, S_HORN, S_PLACE, S_REMOVE,
    S_UI, S_SLASH, S_RIP, S_DEATH, S_WIN, S_HIT, S_GROW, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume;
    float w1, w2, gust; u32 r; volatile float heart, heartRate, drone; float hPh, hEnv, dPh1, dPh2, dPh3;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f) * tmin(1.0f, i / 30.0f); snd[id][i] *= e / pk; }
    }
    void synth() {
        r = 77713; float a = 0, b = 0, c = 0;
        make(S_SQUELCH, 0.35f, [&](float t) { float x = n(); a += (x - a) * (0.08f + 0.3f * t); b += (a - b) * 0.2f; return (a - b * .5f) * expf(-t * 9) * (1 + .8f * sinf(t * 260 + sinf(t * 40) * 3)); }); a = b = 0;
        make(S_CRUNCH, 0.35f, [&](float t) { float x = n(); a *= 0.995f; if (rnd01(r) < 0.03f * expf(-t * 8)) a = 1; b += (x - b) * 0.5f; return (x - b) * a * expf(-t * 7) + sinf(2 * PI * 120 * t) * expf(-t * 30) * .5f; }); a = b = 0;
        make(S_ROAR, 2.2f, [&](float t) {   // a wet, bubbling bellow: detuned saws through a growling filter
            float f0 = 58 + 22 * sinf(t * 2.2f) - 12 * t; float ph = t * f0, s1 = (ph - floorf(ph)) * 2 - 1, ph2 = t * f0 * 1.51f, s2 = (ph2 - floorf(ph2)) * 2 - 1;
            float x = n(); a += ((s1 + s2 * .7f) * (0.6f + 0.4f * sinf(t * 70 + sinf(t * 13) * 4)) + x * .5f - a) * 0.18f; b += (x - b) * 0.05f;
            return (a + b * .8f) * tmin(1.0f, t * 6) * expf(-t * 1.1f); }); a = b = 0;
        make(S_SCREAM, 0.9f, [&](float t) { float vib = sinf(t * 38) * 25 + sinf(t * 7) * 30; float f = 520 + 380 * sinf(PI * tmin(1.0f, t / .9f)) + vib; a += f / RATE; float ph = a - floorf(a);
            float v = (ph < .5f ? 1.0f : -1.0f) * .3f + sinf(2 * PI * ph) * .5f + sinf(4 * PI * ph) * .3f; b += (n() - b) * .3f; return (v + b * .25f) * sinf(PI * tmin(1.0f, t / .9f)); }); a = b = 0;
        make(S_CLANG, 0.6f, [&](float t) { return (sinf(2 * PI * 1230 * t) + .7f * sinf(2 * PI * 1871 * t) + .5f * sinf(2 * PI * 2783 * t) + n() * .4f * expf(-t * 60)) * expf(-t * 9); });
        make(S_WHOOSH, 0.35f, [&](float t) { float x = n(), f = 0.05f + 0.3f * sinf(PI * t / .35f); a += (x - a) * f; return a * sinf(PI * t / .35f); }); a = 0;
        make(S_THUNK, 0.25f, [&](float t) { a += (n() - a) * 0.2f; return a * expf(-t * 30) + sinf(2 * PI * (180 - 300 * t) * t) * expf(-t * 25); }); a = 0;
        make(S_CRASH, 1.6f, [&](float t) { float x = n(); a += (x - a) * 0.1f; b *= 0.997f; if (rnd01(r) < 0.004f * expf(-t * 2)) b = 1; c += (x - c) * 0.02f; return a * b * 1.5f + c * 3 * expf(-t * 3) + (x - a) * expf(-t * 12) * .5f; }); a = b = c = 0;
        make(S_SKULL, 0.25f, [&](float t) { return (sinf(2 * PI * 900 * t) * .6f + sinf(2 * PI * 1450 * t) * .4f + n() * .3f) * expf(-t * 30) + (t > .07f ? (sinf(2 * PI * 1100 * (t - .07f)) * .5f) * expf(-(t - .07f) * 35) : 0); });
        make(S_DEPOSIT, 2.0f, [&](float t) {   // an organ-like minor chord with a wet swell
            float s = 0; const float fr[4] = { 110, 130.8f, 164.8f, 220 }; for (int i = 0; i < 4; i++) { float ph = t * fr[i]; s += ((ph - floorf(ph)) * 2 - 1) * .25f + sinf(2 * PI * fr[i] * 2 * t) * .1f; }
            a += (s - a) * 0.1f; return a * tmin(1.0f, t * 4) * expf(-t * 1.4f); }); a = 0;
        make(S_STEP, 0.18f, [&](float t) { float x = n(); a += (x - a) * 0.12f; return a * expf(-t * 30) * 2 + sinf(2 * PI * 70 * t) * expf(-t * 35); }); a = 0;
        make(S_CHOMP, 0.3f, [&](float t) { float x = n(); a += (x - a) * .4f; float k = expf(-t * 40) + (t > .1f ? expf(-(t - .1f) * 25) * .8f : 0); return (x - a * .3f) * k + sinf(2 * PI * 90 * t) * expf(-t * 15); }); a = 0;
        make(S_HORN, 2.6f, [&](float t) { float f = 146.8f * (t < .4f ? .94f + .06f * t / .4f : 1.0f); a += f / RATE; float ph = a - floorf(a); float s = ((ph * 2 - 1) * .5f + sinf(2 * PI * ph) * .5f) * (1 + .03f * sinf(t * 30)); b += (s - b) * .15f; return b * tmin(1.0f, t * 5) * (t > 2.0f ? (2.6f - t) / .6f : 1); }); a = b = 0;
        make(S_PLACE, 0.3f, [&](float t) { float x = n(); a += (x - a) * .25f; return a * expf(-t * 18) + sinf(2 * PI * (260 - 300 * t) * t) * expf(-t * 14) * .8f; }); a = 0;
        make(S_REMOVE, 0.35f, [&](float t) { float x = n(); a += (x - a) * (.05f + t); return a * expf(-t * 10) + sinf(2 * PI * (120 + 300 * t) * t) * expf(-t * 12) * .5f; }); a = 0;
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 520 * t) * expf(-t * 60); });
        make(S_SLASH, 0.3f, [&](float t) { float x = n(); a += (x - a) * (.6f - t * 1.5f); return (x - a) * sinf(PI * tmin(1.0f, t / .12f)) * expf(-t * 12); }); a = 0;
        make(S_RIP, 0.6f, [&](float t) { float x = n(); a *= 0.99f; if (rnd01(r) < 0.02f) a = 1; b += (x - b) * .15f; return x * a * .7f * expf(-t * 4) + b * expf(-t * 6) * 1.5f + sinf(2 * PI * 80 * t) * expf(-t * 10); }); a = b = 0;
        make(S_DEATH, 3.0f, [&](float t) { float f0 = 70 - 30 * t; a += f0 / RATE; float ph = a - floorf(a); b += (n() - b) * .04f; return ((ph * 2 - 1) * .6f * expf(-t * .9f) + b * 4 * expf(-t * 1.5f)) * tmin(1.0f, t * 20); }); a = b = 0;
        make(S_WIN, 3.5f, [&](float t) { float s = 0; const float fr[5] = { 73.4f, 110, 146.8f, 174.6f, 220 }; for (int i = 0; i < 5; i++) s += sinf(2 * PI * fr[i] * t + sinf(t * 3 + i) * .5f) * (i == 3 ? .5f : .3f); return s * tmin(1.0f, t) * expf(-t * .6f); });
        make(S_HIT, 0.2f, [&](float t) { float x = n(); a += (x - a) * .3f; return a * expf(-t * 25) + sinf(2 * PI * 150 * t) * expf(-t * 30) * .7f; }); a = 0;
        make(S_GROW, 0.5f, [&](float t) { float x = n(); a += (x - a) * (0.02f + .2f * t); return a * sinf(PI * t / .5f) * (1 + .5f * sinf(t * 120)); }); a = 0;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2];
        for (int i = 0; i < N; i++) {
            float x = n(); gust += (n() * .5f + .5f - gust) * 0.00005f; float f = 0.004f + 0.015f * gust; w1 += (x - w1) * f; w2 += (w1 - w2) * f * 1.6f; float wind = w2 * 0.5f;
            // the heartbeat under corrupted ground: lub-dub
            hPh += heartRate / RATE; if (hPh >= 1) hPh -= 1; float lub = hPh < .12f ? sinf(PI * hPh / .12f) : 0, dub = (hPh > .2f && hPh < .3f) ? sinf(PI * (hPh - .2f) / .1f) * .7f : 0;
            hEnv = lub + dub; float hb = sinf(2 * PI * 48 * (hPh)) * 0 + sinf(hPh * 2 * PI * 40 * 1.0f) * hEnv * heart * 0.45f;
            dPh1 += 55.0f / RATE; dPh2 += 55.4f / RATE; dPh3 += 82.6f / RATE; float dr = (sinf(2 * PI * dPh1) + sinf(2 * PI * dPh2) + .5f * sinf(2 * PI * dPh3)) * .05f * drone;
            m[i * 2] = wind * .8f + hb + dr; m[i * 2 + 1] = wind * .7f + hb + dr;
        }
        if (dPh1 > 1000) { dPh1 -= floorf(dPh1); dPh2 -= floorf(dPh2); dPh3 -= floorf(dPh3); }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol) {
        ok = false; volume = vol; w1 = w2 = 0; gust = .4f; quit = false; heart = 0; heartRate = 1.1f; drone = 0; hPh = hEnv = dPh1 = dPh2 = dPh3 = 0; InitializeCriticalSection(&cs); synth();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float rate) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate); }
    // rel: source relative to the listener, right: listener's right
    void at(int id, vec3 rel, vec3 right, float gain, float ref = 12, float rate = 1) {
        float d = len(rel), g = gain * ref / (ref + d); if (g < 0.01f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.7f : 0;
        add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate);
    }
};

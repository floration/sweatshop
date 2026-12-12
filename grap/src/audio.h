// audio.h - every sound is synthesised at startup and mixed by hand into waveOut. Under it all, a low drone that never stops.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CLACK, S_CLANG, S_KNOCK, S_BOOM, S_WHOOSH, S_WAIL, S_CHIME, S_BELL, S_FUSE, S_UI, S_THUNDER, S_FAIL, S_TICK, S_THUD, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r, lp, zl; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, music; u32 r;
    double ph[6]; float lpL, lpR, w1, w2, gust; double t; double pitch = 1, pitchNow = 1;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 600.0f); snd[id][i] *= e / pk; } }
    void synth() {
        r = 4242; float a = 0, b = 0, c = 0;
        make(S_CLACK, 0.32f, [&](float t) { float x = n(); a += (x - a) * 0.35f; return (x - a) * expf(-t * 90) * 1.2f + sinf(2 * PI * 880 * t + sinf(2 * PI * 1210 * t) * .8f) * expf(-t * 38) * .7f + a * expf(-t * 25) * .8f; }); a = 0;
        make(S_CLANG, 1.6f, [&](float t) { static const float F[6] = { 311, 742, 1187, 1693, 2271, 3017 }; float s = 0; for (int i = 0; i < 6; i++) s += sinf(2 * PI * F[i] * t * (1 + .002f * sinf(t * 9))) * expf(-t * (2.5f + i * 1.6f)) / (1 + i * .35f); return s + n() * expf(-t * 120) * .6f; });
        make(S_KNOCK, 0.25f, [&](float t) { a += (n() - a) * 0.12f; return a * expf(-t * 40) * 2.0f + sinf(2 * PI * (330 - 120 * t) * t) * expf(-t * 30); }); a = 0;
        make(S_BOOM, 3.2f, [&](float t) { float x = n(); a += (x - a) * (0.02f + 0.3f * expf(-t * 12)); b += (x - b) * 0.006f; float crk = (rnd01(r) > 0.9993f - 0.002f * expf(-t * 3)) ? n() * 3 : 0; c += (crk - c) * .5f;
            return a * expf(-t * 4.5f) * 2.2f + b * expf(-t * 1.1f) * 6 + sinf(2 * PI * (55 * t - 18 * t * t)) * expf(-t * 3.2f) * 1.4f + c * expf(-t * 1.5f); }); a = b = c = 0;
        make(S_WHOOSH, 0.6f, [&](float t) { float x = n(), f = 0.04f + 0.3f * sinf(PI * t / .6f); a += f * (x - a - b * .3f); b += f * a; return a * sinf(PI * tmin(1.0f, t / .6f)); }); a = b = 0;
        make(S_WAIL, 1.9f, [&](float t) { float f0 = 640 * expf(-t * 1.1f) + 90, vib = 1 + .03f * sinf(2 * PI * 6.5f * t); c += 2 * PI * f0 * vib / RATE; float saw = 0; for (int k = 1; k < 9; k++) saw += sinf(c * k) / k * (k == 2 || k == 3 ? 1.6f : 1);
            a += (saw - a) * 0.25f; return (a * 0.8f + n() * .12f) * tmin(1.0f, t * 12) * expf(-t * 1.2f); }); a = c = 0;
        make(S_CHIME, 2.4f, [&](float t) { return (sinf(2 * PI * 1244 * t) + .7f * sinf(2 * PI * 1866 * t) * expf(-t) + .5f * sinf(2 * PI * 2793 * t) * expf(-t * 2) + .4f * sinf(2 * PI * 622 * t)) * expf(-t * 1.6f) * tmin(1.0f, t * 300); });
        make(S_BELL, 6.0f, [&](float t) { static const float P[7] = { .5f, 1, 1.19f, 1.5f, 2, 2.52f, 3.01f }, D[7] = { .35f, .6f, .9f, .8f, 1.1f, 1.6f, 2.2f }; float s = 0; for (int i = 0; i < 7; i++) s += sinf(2 * PI * 98 * P[i] * t) * expf(-t * D[i]) / (1 + i * .2f); return s * tmin(1.0f, t * 400) + n() * expf(-t * 60) * .3f; });
        make(S_FUSE, 0.6f, [&](float t) { float x = n(); a += (x - a) * .6f; return (x - a) * (0.6f + 0.4f * (rnd01(r) > .97f ? 2.0f : 0)) * tmin(1.0f, t * 30); }); a = 0;
        make(S_UI, 0.07f, [&](float t) { return sinf(2 * PI * 330 * t) * expf(-t * 50) + sinf(2 * PI * 990 * t) * expf(-t * 80) * .3f; });
        make(S_THUNDER, 4.5f, [&](float t) { float x = n(); a += (x - a) * 0.012f; b += (x - b) * 0.08f; float env = expf(-t * .8f) * (0.6f + 0.4f * sinf(t * 7 + sinf(t * 3) * 2)); return a * 9 * env + b * expf(-t * 6) * 1.5f; }); a = b = 0;
        make(S_FAIL, 3.0f, [&](float t) { float f = 110 * expf(-t * .25f); c += 2 * PI * f / RATE; return (sinf(c) + .5f * sinf(c * 1.5f) + .3f * sinf(c * 2.02f)) * expf(-t * .9f) * tmin(1.0f, t * 20); }); c = 0;
        make(S_TICK, 0.35f, [&](float t) { float f = t < .07f ? 784 : 1175; return (sinf(2 * PI * f * t) + .3f * sinf(2 * PI * f * 3 * t)) * expf(-fmodf(t, .07f) * 30) * (t < .07f ? .7f : expf(-(t - .07f) * 10)); });
        make(S_THUD, 0.4f, [&](float t) { a += (n() - a) * 0.05f; return a * expf(-t * 14) * 3 + sinf(2 * PI * (70 - 30 * t) * t) * expf(-t * 18); }); a = 0;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2]; static const double F[6] = { 36.71, 55.0, 73.42, 87.31, 110.0, 146.83 };   // D minor, low
        for (int i = 0; i < N; i++) {
            pitchNow += (pitch - pitchNow) * 0.00002;   // glides to the arena's key over a second or so
            t += 1.0 / RATE; float L = 0, Rr = 0; for (int k = 0; k < 6; k++) { ph[k] += F[k] * pitchNow * (1 + 0.003 * sin(t * (0.3 + k * 0.17))) / RATE; if (ph[k] > 1) ph[k] -= 1; float s = (float)(ph[k] * 2 - 1); float g = (float)(0.5 + 0.5 * sin(t * (0.11 + k * 0.07) + k)); if (k & 1) Rr += s * g; else L += s * g; }
            float cut = 0.006f + 0.004f * (float)sin(t * 0.09); lpL += (L - lpL) * cut; lpR += (Rr - lpR) * cut; float x = n(); gust += (n() * .5f + .5f - gust) * .00004f; w1 += (x - w1) * (0.01f + 0.03f * gust); w2 += (w1 - w2) * .05f;
            float mu = music; m[i * 2] = lpL * 0.22f * mu + w2 * 0.5f; m[i * 2 + 1] = lpR * 0.22f * mu + w1 * 0.25f + w2 * 0.3f;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; v.zl += (x - v.zl) * v.lp; m[i * 2] += v.zl * v.l; m[i * 2 + 1] += v.zl * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol) {
        ok = false; volume = vol; music = 1; quit = false; memset(ph, 0, sizeof ph); lpL = lpR = w1 = w2 = 0; gust = .4f; t = 0; InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float lp, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.lp = lp; v.zl = 0; v.delay = (int)(delay * RATE); EnterCriticalSection(&cs); if (voices.size() < 64) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, 1, rate, 0); }
    // rel: source relative to the listener, right: listener's right, ref: distance at which it has dropped to half
    void at(int id, vec3 rel, vec3 right, float gain, float ref, float rate = 1) {
        float d = len(rel), g = gain * ref / (ref + d); if (g < 0.004f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.7f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1.0f + d * 0.02f), 0.08f, 1), rate, d / 343.0f);
    }
};

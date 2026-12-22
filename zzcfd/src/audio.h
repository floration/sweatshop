// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_WOOD, S_STONE, S_ASH, S_GRASS, S_OPEN, S_CLOSE, S_RATTLE, S_KNOCK, S_PICK, S_LON, S_LOFF, S_STING, S_WHISPER, S_HEART, S_THUNK, S_STRING, S_DIAL, S_TALLY, S_FAIL, S_TAKEN, S_BOX, S_LAND, S_CHIME, S_PAPER, S_UI, S_GROAN, S_GUST, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 4242;
    volatile float vol = 0.8f, draft = 0, fear = 0, root = 41, air = 0.5f; float cr = 41, ca = 0, cd = 0, cf = 0, w1 = 0, w2 = 0, n1 = 0; double ph[6] = {}, tt = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 400.0f) / pk;
    }
    void echo(int id, float d, float g, int k) { auto s = snd[id]; size_t o = (size_t)(d * RATE); snd[id].resize(s.size() + o * k, 0); float a = 1; for (int j = 1; j <= k; j++) { a *= g; for (size_t i = 0; i < s.size(); i++) snd[id][i + o * j] += s[i] * a; } }
    void synth() {
        float a = 0, b = 0, c = 0; const float T = 2 * PI;
        make(S_WOOD, 0.22f, [&](float t) { a += (n() - a) * 0.12f; return a * expf(-t * 38) * 1.6f + sinf(T * 92 * t) * expf(-t * 30) + (t > 0.05f ? sinf(T * (310 + 90 * sinf(t * 60)) * t) * expf(-(t - 0.05f) * 40) * 0.12f : 0); });
        a = b = 0; make(S_STONE, 0.18f, [&](float t) { float x = n(); a += (x - a) * 0.4f; b += (x - b) * 0.05f; return (x - a) * expf(-t * 70) * 0.5f + b * expf(-t * 35) * 3; });
        a = 0; make(S_ASH, 0.26f, [&](float t) { float x = n(); a += (x - a) * 0.25f; return (a + (x - a) * 0.4f) * sinf(PI * t / 0.26f) * (0.6f + 0.4f * n()); });
        a = 0; make(S_GRASS, 0.22f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (x - a) * sinf(PI * t / 0.22f); });
        a = b = c = 0; make(S_OPEN, 1.15f, [&](float t) { // stick and slip on a dry hinge
            float f = 210 + 160 * sinf(t * 2.3f) + 60 * sinf(t * 11); c += (12 + 34 * sinf(PI * t / 1.15f)) / RATE; float p = c - floorf(c), e = expf(-p * 5); a += f / RATE; float q = a - floorf(a); b += (n() - b) * 0.05f; return ((q < 0.5f ? 1.0f : -1.0f) * 0.5f + sinf(T * a * 2.76f) * 0.6f) * e * sinf(PI * tmin(1.0f, t / 1.15f)) + b * expf(-t * 25) * 3; });
        a = b = 0; make(S_CLOSE, 0.7f, [&](float t) { float x = n(); a += (x - a) * 0.08f; b += (x - b) * 0.5f; return a * expf(-t * 16) * 3 + sinf(T * (74 - 30 * t) * t) * expf(-t * 11) * 1.4f + (x - b) * expf(-t * 90) + (t > 0.09f ? (x - b) * expf(-(t - 0.09f) * 120) * 0.6f : 0); }); echo(S_CLOSE, 0.13f, 0.28f, 3);
        make(S_RATTLE, 0.5f, [&](float t) { float u = fmodf(t, 0.085f); return (n() * 0.6f + sinf(T * 640 * u) + sinf(T * 1130 * u) * 0.5f) * expf(-u * 70) * expf(-t * 3); });
        a = 0; make(S_KNOCK, 1.5f, [&](float t) { float s = 0; float at[3] = { 0, 0.42f, 0.84f }; float x = n(); a += (x - a) * 0.15f; for (float q : at) if (t > q) { float u = t - q; s += (sinf(T * 118 * u) + sinf(T * 187 * u) * 0.5f + a * 1.5f) * expf(-u * 26); } return s; }); echo(S_KNOCK, 0.19f, 0.3f, 3);
        make(S_PICK, 1.0f, [&](float t) { return (sinf(T * 523 * t) + sinf(T * 1318 * t) * 0.5f + sinf(T * 2217 * t) * 0.25f) * expf(-t * 5) + n() * expf(-t * 140) * 0.4f; });
        a = 0; make(S_LON, 0.4f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return (t < 0.02f ? x : 0) + (x - a) * smooth(0.04f, 0.12f, t) * expf(-t * 9) + a * smooth(0.05f, 0.2f, t) * expf(-t * 8); });
        a = 0; make(S_LOFF, 0.35f, [&](float t) { float x = n(); a += (x - a) * (0.3f - 0.6f * t); return a * expf(-t * 11); });
        a = b = c = 0; make(S_STING, 2.6f, [&](float t) { float s = 0; static const float f[5] = { 233, 247, 349, 370, 523 }; for (int i = 0; i < 5; i++) { float g = f[i] * (1 + 0.012f * sinf(t * (17 + i))); float p = fmodf(g * t, 1.0f); s += (p * 2 - 1) * 0.25f; } a += (s - a) * 0.35f; b += (n() - b) * 0.02f; return a * tmin(1.0f, t * 60) * expf(-t * 1.6f) + b * expf(-t * 2) * 5; });
        a = b = 0; make(S_WHISPER, 2.4f, [&](float t) { float x = n(); a += (x - a) * (0.45f + 0.25f * sinf(t * 19)); b += (a - b) * 0.2f; float syl = tmax(0.0f, sinf(t * 13 + 2 * sinf(t * 3.7f))); return (a - b) * syl * syl * sinf(PI * t / 2.4f); });
        make(S_HEART, 0.7f, [&](float t) { auto th = [&](float t0, float f, float g) { float u = t - t0; return u < 0 ? 0.0f : sinf(T * f * u * (1 - u * 0.6f)) * expf(-u * 15) * g * tmin(1.0f, u * 200); }; return th(0, 50, 1) + th(0.22f, 42, 0.7f); });
        a = b = 0; make(S_THUNK, 1.1f, [&](float t) { float x = n(); a += (x - a) * 0.03f; b += (x - b) * 0.3f; return a * expf(-t * 5) * 6 + sinf(T * 49 * t) * expf(-t * 6) + (t < 0.35f ? b * (0.5f + 0.5f * sinf(T * 31 * t)) * 0.5f : 0); });
        make(S_STRING, 0.5f, [&](float t) { return n() * expf(-t * 60) * 0.5f + sinf(T * (880 + 260 * t) * t) * expf(-t * 14) * 0.7f + (t > 0.1f ? sinf(T * 1760 * t) * expf(-(t - 0.1f) * 22) * 0.4f : 0); });
        make(S_DIAL, 0.08f, [&](float t) { return (sinf(T * 1450 * t) + n() * 0.6f) * expf(-t * 90); });
        a = 0; make(S_TALLY, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.4f; return (x - a) * (0.4f + 0.6f * fabsf(sinf(t * 140))) * sinf(PI * t / 0.45f); });
        a = b = 0; make(S_FAIL, 2.0f, [&](float t) { a += (n() - a) * 0.01f; return sinf(T * (62 - 12 * t) * t) * expf(-t * 1.8f) + sinf(T * (65.5f - 12 * t) * t) * expf(-t * 1.8f) + a * 4 * expf(-t * 2); });
        a = b = 0; make(S_TAKEN, 2.8f, [&](float t) { float x = n(); a += (x - a) * (0.02f + 0.3f * t / 2.8f); float s = 0; for (int i = 0; i < 4; i++) { float p = fmodf((70 + i * 9.7f + 260 * t * t / 7.8f) * t, 1.0f); s += p * 2 - 1; } b += (s - b) * 0.2f; return (b * 0.6f + a * 1.6f) * smooth(0, 1.6f, t) * (t > 2.4f ? smooth(2.8f, 2.4f, t) : 1); });
        make(S_BOX, 1.4f, [&](float t) { return (sinf(T * 880 * t) + sinf(T * 2640 * t) * 0.35f + sinf(T * 4752 * t) * 0.12f) * expf(-t * 4.5f); });
        a = 0; make(S_LAND, 0.3f, [&](float t) { a += (n() - a) * 0.06f; return a * expf(-t * 16) * 4 + sinf(T * 66 * t) * expf(-t * 18); });
        make(S_CHIME, 3.2f, [&](float t) { float s = 0; static const float f[4] = { 220, 277.2f, 330, 554 }; for (int i = 0; i < 4; i++) s += sinf(T * f[i] * t + sinf(T * 3 * t) * 0.2f) * expf(-t * (1.0f + i * 0.4f)) * tmin(1.0f, tmax(0.0f, (t - i * 0.12f) * 20)); return s; });
        a = 0; make(S_PAPER, 0.35f, [&](float t) { float x = n(); a += (x - a) * 0.6f; return (x - a) * (sinf(t * 90) > 0.2f ? 1 : 0.2f) * sinf(PI * t / 0.35f); });
        make(S_UI, 0.07f, [&](float t) { return sinf(T * 330 * t) * expf(-t * 50); });
        a = b = c = 0; make(S_GROAN, 3.4f, [&](float t) { c += (46 + 13 * sinf(t * 1.7f) + 3 * sinf(t * 23)) / RATE; float p = c - floorf(c); a += ((1 - 2 * p) - a) * (0.04f + 0.03f * sinf(t * 2.6f)); b += (n() - b) * 0.03f; return (a * 1.5f + b * 1.4f) * sinf(PI * t / 3.4f); }); echo(S_GROAN, 0.31f, 0.35f, 2);
        a = b = 0; make(S_GUST, 1.3f, [&](float t) { float x = n(); a += (x - a) * (0.03f + 0.1f * sinf(PI * t / 1.3f)); return a * sinf(PI * t / 1.3f); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mix(short* o) {
        static float m[N * 2]; cr += (root - cr) * 0.01f; ca += (air - ca) * 0.02f; cd += (draft - cd) * 0.03f; cf += (fear - cf) * 0.05f;
        for (int i = 0; i < N; i++) { // the room tone: a low chord that never quite agrees with itself, wind through a gap, and a high thin note when it is near
            tt += 1.0 / RATE; float t = (float)tt; static const float K[6] = { 1, 1.004f, 1.5f, 1.189f, 2.007f, 11.3f }; float s = 0; for (int k = 0; k < 6; k++) { ph[k] += cr * K[k] / RATE; if (ph[k] > 1) ph[k] -= 1; float v = sinf(2 * PI * (float)ph[k]); float g = k == 5 ? cf * cf * 0.05f * (0.6f + 0.4f * sinf(t * 31)) : k == 3 ? 0.030f * (0.5f + 0.5f * sinf(t * 0.13f)) : 0.040f * (0.65f + 0.35f * sinf(t * (0.21f + k * 0.07f))); s += v * g; }
            float x = n(); n1 += (x - n1) * 0.006f; float f = 0.012f + 0.05f * (0.5f + 0.5f * sinf(t * 0.6f + sinf(t * 0.23f) * 2)) * cd; w1 += (x - w1) * f; w2 += (w1 - w2) * f; float wind = (w1 - w2) * (0.10f + 1.6f * cd); float q = s + n1 * 0.5f * ca + wind; m[i * 2] = q; m[i * 2 + 1] = s * 0.96f + n1 * 0.5f * ca + wind * (0.75f + 0.25f * sinf(t * 0.9f)); }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs); for (int i = 0; i < N * 2; i++) { float x = m[i] * vol * 1.2f; x = x / (1 + fabsf(x) * 0.5f) * 1.3f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float l, float rr, float rate) { if (!ok) return; Voice v = { &snd[id], 0, rate, l, rr }; EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { play(id, g, g, rate); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) { float d = len(rel), g = gain / (1 + d * d * 0.03f), pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.75f : 0; play(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate); }
};

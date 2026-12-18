// audio.h - waveOut mixer on its own thread. Every sound is synthesised at startup; the music is a chiptune
// march (Yankee Doodle, public domain) with oom-pah bass and a snare, and it speeds up as the waves climb.
#pragma once
#include "base.h"
#include <mmsystem.h>

enum Snd { S_RIFLE, S_PEW, S_BOLT, S_CLACK, S_POP, S_HIT, S_BOOM, S_COIN, S_CASH, S_POWER, S_HURT, S_DIE, S_WAVE, S_LASER, S_MUSKET, S_PAPER,
    S_CLICK, S_BUY, S_SCREECH, S_DRY, S_HORN, S_FIREWORK, S_DENY, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float g, pan; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th;
    volatile bool quit; bool ok; volatile float volume; volatile bool sfxOn, musicOn; volatile float tempo, musicK; Rng r;
    double lastPlay[S_COUNT];
    // music state
    double mt; int lastStep; float leadF, leadEnv, leadPh, bassF, bassEnv, bassPh, snEnv, hatEnv; float lp1;

    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float sq(float ph) { return ph - floorf(ph) < 0.5f ? 1.0f : -1.0f; }
    void synth() {
        r.s = 777; float a = 0, b = 0; float ph = 0;
        a = b = 0; make(S_RIFLE, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.25f; b += (a - b) * 0.04f; return x * expf(-t * 70) * 1.2f + a * expf(-t * 18) * 1.6f + sinf(2 * PI * 70 * t) * expf(-t * 22) + b * expf(-t * 5) * 2; });
        a = 0; make(S_PEW, 0.09f, [&](float t) { float x = n(); a += (x - a) * 0.4f; ph += (900 - 6000 * t) / RATE; return sq(ph) * 0.4f * expf(-t * 30) + a * expf(-t * 50); });
        make(S_BOLT, 0.25f, [&](float t) { auto k = [&](float t0, float f) { float u = t - t0; return u < 0 ? 0.0f : (n() * 0.8f + sinf(2 * PI * f * u)) * expf(-u * 90); }; return k(0, 1800) + k(0.11f, 1300) * 1.2f; });
        make(S_CLACK, 0.12f, [&](float t) { return (n() * 0.6f + sinf(2 * PI * 2400 * t)) * expf(-t * 70); });
        a = 0; make(S_POP, 0.18f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (x - a * 0.5f) * expf(-t * 40) + sinf(2 * PI * 300 * t) * expf(-t * 30) * 0.5f; });
        a = 0; make(S_HIT, 0.12f, [&](float t) { float x = n(); a += (x - a) * 0.2f; return a * 2 * expf(-t * 40) + sinf(2 * PI * (180 - 600 * t) * t) * expf(-t * 35); });
        a = b = 0; make(S_BOOM, 1.2f, [&](float t) { float x = n(); a += (x - a) * (0.08f + 0.2f * expf(-t * 8)); b += (a - b) * 0.05f; return a * expf(-t * 5) * 2 + b * expf(-t * 2) * 3 + sinf(2 * PI * 45 * t) * expf(-t * 6) * 0.8f; });
        make(S_COIN, 0.22f, [&](float t) { float f = t < 0.06f ? 988 : 1319; return sq(f * t) * 0.35f * expf(-t * 12); });
        make(S_CASH, 0.7f, [&](float t) { float u = t - 0.12f; float bell = u > 0 ? (sinf(2 * PI * 2093 * u) + 0.6f * sinf(2 * PI * 2637 * u) + 0.4f * sinf(2 * PI * 3136 * u)) * expf(-u * 6) : 0; return bell + (t < 0.1f ? n() * expf(-t * 40) * 0.8f : 0); });
        make(S_POWER, 0.6f, [&](float t) { static const float F[6] = { 523, 659, 784, 1047, 1319, 1568 }; int k = tmin(5, (int)(t / 0.07f)); return sq(F[k] * t) * 0.3f * (1 - t / 0.6f) + sinf(2 * PI * F[k] * 2 * t) * 0.15f; });
        a = 0; make(S_HURT, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return sq((220 - 200 * t) * t) * 0.5f * expf(-t * 5) + a * expf(-t * 12); });
        make(S_DIE, 2.2f, [&](float t) { int k = tmin(3, (int)(t / 0.35f)); static const float F[4] = { 392, 370, 349, 330 }; float f = F[k] * (k == 3 ? 1 + 0.02f * sinf(t * 40) : 1); return sq(f * t) * 0.35f * (k == 3 ? expf(-(t - 1.05f) * 1.5f) : 1.0f) + sq(f * 0.5f * t) * 0.2f; });
        make(S_WAVE, 1.1f, [&](float t) { static const float F[4] = { 392, 523, 659, 784 }; int k = tmin(3, (int)(t / 0.12f)); float e = k == 3 ? expf(-(t - 0.36f) * 2.5f) : 1.0f; return (sq(F[k] * t) * 0.3f + sq(F[k] * 1.005f * t) * 0.2f) * e; });
        make(S_LASER, 0.25f, [&](float t) { return sq((1800 - 5000 * t) * t) * 0.5f * expf(-t * 10); });
        a = 0; make(S_MUSKET, 0.6f, [&](float t) { float x = n(); a += (x - a) * 0.12f; return x * expf(-t * 60) + a * 2 * expf(-t * 8); });
        a = 0; make(S_PAPER, 0.2f, [&](float t) { float x = n(); a += (x - a) * 0.7f; return (x - a) * expf(-t * 15) * (0.5f + 0.5f * sinf(t * 200)); });
        make(S_CLICK, 0.04f, [&](float t) { return sinf(2 * PI * 1000 * t) * expf(-t * 120); });
        make(S_BUY, 0.5f, [&](float t) { float f = t < 0.1f ? 784 : t < 0.2f ? 988 : 1175; return sq(f * t) * 0.3f * expf(-t * 3); });
        make(S_SCREECH, 0.7f, [&](float t) { float f = 2400 + 600 * sinf(t * 40) - 1500 * t; ph += f / RATE; return (sinf(2 * PI * ph) * 0.6f + n() * 0.3f) * sinf(PI * t / 0.7f); });
        make(S_DRY, 0.06f, [&](float t) { return n() * expf(-t * 150); });
        make(S_HORN, 1.6f, [&](float t) { float v = 0; static const float F[3] = { 73.4f, 110, 146.8f }; for (int i = 0; i < 3; i++) { float p = F[i] * t; v += (p - floorf(p)) * 2 - 1; } return v * smooth(0, 0.08f, t) * expf(-t * 1.2f); });
        a = 0; make(S_FIREWORK, 0.9f, [&](float t) { float x = n(); a += (x - a) * 0.3f; float crackle = (r.f() < 0.02f ? n() * 3 : 0) * smooth(0.15f, 0.25f, t); return a * expf(-t * 12) * 1.5f + crackle * expf(-(t - 0.2f) * 4); });
        make(S_DENY, 0.25f, [&](float t) { return sq(150 * t) * 0.4f * (t < 0.1f || t > 0.14f ? 1 : 0); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 30); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    float music() {
        // Yankee Doodle in G, eighth notes (0 = rest). 4 bars verse, 4 bars chorus-ish
        static const int MEL[64] = { 67, 67, 69, 71, 67, 71, 69, 62, 67, 67, 69, 71, 67, 0, 66, 0,
                                     67, 67, 69, 71, 72, 71, 69, 67, 66, 62, 64, 66, 67, 0, 67, 0,
                                     64, 66, 64, 62, 64, 66, 67, 0, 62, 64, 62, 60, 59, 0, 62, 0,
                                     64, 66, 64, 62, 64, 66, 67, 64, 62, 67, 66, 69, 67, 0, 67, 0 };
        static const int BAS[16] = { 43, 50, 43, 50, 43, 50, 38, 45, 43, 50, 48, 50, 38, 45, 43, 50 };
        float bpm = 132 * tempo; double eighth = 60.0 / bpm / 2.0; mt += 1.0 / RATE; int step = (int)(mt / eighth);
        if (step != lastStep) { lastStep = step; int m = MEL[step & 63]; if (m) { leadF = mtof((float)m + 12); leadEnv = 1; }
            bassF = mtof((float)BAS[(step >> 1) & 15] - (step & 1 ? 0 : 0)); if (!(step & 1)) bassEnv = 1; if ((step & 3) == 2) snEnv = 1; hatEnv = 0.6f; }
        leadPh += leadF / RATE; leadEnv *= 0.99988f; float lead = ((leadPh - floorf(leadPh)) < 0.25f ? 1.0f : -1.0f) * leadEnv * 0.22f;
        bassPh += bassF / RATE; bassEnv *= 0.99975f; float tri = fabsf((bassPh - floorf(bassPh)) * 4 - 2) - 1; float bass = tri * bassEnv * 0.35f;
        snEnv *= 0.9992f; hatEnv *= 0.997f; float x = n(); lp1 += (x - lp1) * 0.5f; float sn = (x - lp1 * 0.3f) * snEnv * 0.25f + (x - lp1) * hatEnv * 0.05f;
        return lead + bass + sn;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        bool mus = musicOn && musicK > 0.001f;
        for (int i = 0; i < N; i++) { float v = mus ? music() * musicK : 0; m[i * 2] = v; m[i * 2 + 1] = v; }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; float gl = v.g * sqrtf(0.5f * (1 - v.pan)) * 1.41f, gr = v.g * sqrtf(0.5f * (1 + v.pan)) * 1.41f;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * gl; m[i * 2 + 1] += x * gr; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        ok = false; volume = 0.55f; quit = false; sfxOn = true; musicOn = true; tempo = 1; musicK = 0; mt = 0; lastStep = -1; leadF = 440; leadEnv = 0; leadPh = 0; bassF = 110; bassEnv = 0; bassPh = 0; snEnv = 0; hatEnv = 0; lp1 = 0;
        for (int i = 0; i < S_COUNT; i++) lastPlay[i] = -1;
        InitializeCriticalSection(&cs); synth();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    // gap: the same sound is not restarted more often than this (keeps the chaos from turning into noise)
    void play(int id, float g = 1, float pan = 0, float rate = 1, float gap = 0.03f) {
        if (!ok || !sfxOn) return; double t = nowSec(); if (t - lastPlay[id] < gap) return; lastPlay[id] = t;
        Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.g = g; v.pan = clampf(pan, -1, 1);
        EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs);
    }
};
static Audio g_au;

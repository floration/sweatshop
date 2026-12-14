// audio.h - everything you hear is synthesised: effects at startup, an ambient space score live in the mixer thread
// (slow drifting pad chords, a sub drone, distant bell arpeggios), plus a station hum that follows how busy you are.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CLICK, S_BUILD, S_REMOVE, S_ERROR, S_DONE, S_LAUNCH, S_ALERT, S_ARRIVE, S_ROTATE, SND_COUNT };

struct Pad {
    static const int RATE = 44100;
    double t = 0; int chord = -1; float chordT = 0; u32 r = 99;
    float ph[8] = {}, fr[8] = {}, ft[8] = {}, lp1 = 0, lp2 = 0, subPh = 0, subF = 55;
    struct Bell { float f, ph, env; bool on; } bells[8] = {};
    float bellT = 0;
    static float midi(float n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }
    void next() {
        static const int CH[6][4] = { { 50, 57, 62, 66 }, { 47, 54, 59, 62 }, { 43, 50, 55, 59 }, { 45, 52, 57, 61 }, { 48, 55, 60, 64 }, { 45, 52, 55, 62 } };
        chord = (chord + 1 + (rnd01(r) < 0.3f ? 1 : 0)) % 6;
        for (int i = 0; i < 8; i++) ft[i] = midi((float)CH[chord][i & 3] + (i >= 4 ? 12 : 0)) * (1 + (i & 1 ? 0.003f : -0.003f));
        subF = midi((float)CH[chord][0] - 12);
    }
    void sample(float& L, float& R) {
        const float dt = 1.0f / RATE;
        if (chordT <= 0) { next(); chordT = 14 + rnd01(r) * 6; } chordT -= dt;
        float s = 0;
        for (int i = 0; i < 8; i++) { if (fr[i] == 0) fr[i] = ft[i]; fr[i] += (ft[i] - fr[i]) * 0.00004f; ph[i] += fr[i] * dt; ph[i] -= floorf(ph[i]); s += (ph[i] * 2 - 1) * (i >= 4 ? 0.5f : 1.0f); }
        float lfo = 0.5f + 0.5f * sinf((float)t * 0.13f);
        float c = 0.02f + 0.03f * lfo; lp1 += (s - lp1) * c; lp2 += (lp1 - lp2) * c;
        subPh += subF * dt; subPh -= floorf(subPh);
        float out = lp2 * 0.09f + sinf(subPh * 2 * PI) * 0.12f;
        bellT -= dt; if (bellT <= 0) { bellT = 1.2f + rnd01(r) * 3.5f; for (auto& b : bells) if (!b.on) { b.on = true; b.env = 1; b.ph = 0; b.f = ft[(rnd32(r) % 4)] * (rnd01(r) < 0.5f ? 4.0f : 2.0f); break; } }
        float bl = 0, br = 0; int k = 0;
        for (auto& b : bells) { k++; if (!b.on) continue; b.ph += b.f * dt; float x = (sinf(b.ph * 2 * PI) + 0.3f * sinf(b.ph * 2 * PI * 2.76f)) * b.env * 0.05f; b.env *= 0.99993f; if (b.env < 0.001f) b.on = false; if (k & 1) { bl += x; br += x * 0.4f; } else { br += x; bl += x * 0.4f; } }
        L = out + bl; R = out * 0.97f + br; t += dt;
    }
};

struct Audio {
    static const int RATE = 44100, N = 1024, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[SND_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok = false; u32 r;
    volatile float sfxVol = 0.9f, musVol = 0.7f, hum = 0.3f; float musGain = 0, humPh = 0, humLp = 0;
    Pad pad;
    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    void synth() {
        r = 4242; float a = 0, b = 0, c = 0;
        make(S_CLICK, 0.05f, [&](float t) { return sinf(2 * PI * 1900 * t) * expf(-t * 120) + n() * 0.2f * expf(-t * 300); });
        make(S_ROTATE, 0.08f, [&](float t) { return sinf(2 * PI * (900 + 2000 * t) * t) * expf(-t * 60); });
        make(S_BUILD, 0.5f, [&](float t) { b += (n() - b) * 0.15f; a += (70 + 90 * expf(-t * 18)) / RATE; return sinf(2 * PI * a) * expf(-t * 9) + b * 2.0f * expf(-t * 22) + sinf(2 * PI * 2400 * t) * 0.15f * expf(-t * 40); }); a = b = 0;
        make(S_REMOVE, 0.35f, [&](float t) { a += (400 - 700 * t) / RATE; b += (n() - b) * 0.3f; return sinf(2 * PI * a) * expf(-t * 8) * 0.6f + b * expf(-t * 15); }); a = b = 0;
        make(S_ERROR, 0.25f, [&](float t) { float f = 140; a += f / RATE; float sq = fmodf(a, 1.0f) < 0.5f ? 1.0f : -1.0f; return sq * 0.5f * (t < 0.1f || t > 0.14f ? 1.0f : 0.0f) * expf(-t * 6); }); a = 0;
        { float ph[4] = {}; make(S_DONE, 1.6f, [&](float t) { float x = 0; const float nt[4] = { 0, 4, 7, 12 }; for (int i = 0; i < 4; i++) { float tt = t - i * 0.11f; if (tt < 0) continue; float f = 523.25f * powf(2, nt[i] / 12.0f); ph[i] += f / RATE; x += (sinf(2 * PI * ph[i]) + 0.35f * sinf(2 * PI * ph[i] * 2.76f) * expf(-tt * 6)) * expf(-tt * 2.2f); } return x; }); }
        make(S_LAUNCH, 4.0f, [&](float t) { b += (n() - b) * (0.02f + 0.05f * expf(-t)); c += (b - c) * 0.1f; a += (40 + 20 * t) / RATE; float env = tmin(1.0f, t * 2) * tmin(1.0f, (4 - t) * 0.8f); return (c * 4 + sinf(2 * PI * a) * 0.4f) * env; }); a = b = c = 0;
        make(S_ALERT, 0.6f, [&](float t) { float f = fmodf(t, 0.3f) < 0.15f ? 880.0f : 660.0f; a += f / RATE; return sinf(2 * PI * a) * (fmodf(t, 0.15f) < 0.12f ? 1.0f : 0.0f) * 0.7f; }); a = 0;
        make(S_ARRIVE, 1.2f, [&](float t) { b += (n() - b) * 0.04f; a += (220 + 110 * smooth(0, 1, t)) / RATE; return b * 2 * expf(-t * 2) * 0.6f + sinf(2 * PI * a) * 0.3f * expf(-t * 3) + sinf(2 * PI * 1320 * t) * 0.2f * expf(-tmax(0.0f, t - 0.6f) * 8) * (t > 0.6f ? 1.0f : 0.0f); }); a = b = 0;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2];
        float mv = musVol, hm = hum;
        for (int i = 0; i < N; i++) {
            musGain += (mv - musGain) * 0.0005f; float L = 0, R = 0; pad.sample(L, R); m[i * 2] = L * musGain; m[i * 2 + 1] = R * musGain;
            humPh += 50.0f / RATE; humPh -= floorf(humPh); float x = sinf(humPh * 2 * PI) * 0.5f + sinf(humPh * 4 * PI) * 0.3f + n() * 0.15f; humLp += (x - humLp) * 0.05f;
            float h = humLp * hm * 0.06f; m[i * 2] += h; m[i * 2 + 1] += h;
        }
        EnterCriticalSection(&cs);
        float sv = sfxVol;
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l * sv; m[i * 2 + 1] += x * v.r * sv; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i] * 0.9f; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        ok = false; quit = false; InitializeCriticalSection(&cs); synth();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain, float rate = 1, float pan = 0) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; pan = clampf(pan, -1, 1); v.l = gain * sqrtf(0.5f * (1 - pan)) * 1.41f; v.r = gain * sqrtf(0.5f * (1 + pan)) * 1.41f; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};

// audio.h - every sound is synthesised at startup and mixed on a waveOut thread. Under the effects runs a mine bed:
// a low rumble, picks ringing on rock (more of them the more miners you have) and the thump of machinery, plus a slow
// work-song made of a plucked bass and a struck-rail bell that comes and goes.
#pragma once
#include "base.h"
#include "game.h"
#include <windows.h>
#include <mmsystem.h>

enum { I_PICK = S_COUNT, I_THUMP, I_PLUCK, I_BELL, N_SND };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[N_SND]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok;
    volatile float volume, musicVol, pickRate, thumpRate; u32 r; float rum1, rum2, rumPh; double musT, nextT; int step;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void synth() {
        r = 4242; float a = 0, b = 0;
        make(S_DIG, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.08f; float thud = sinf(2 * PI * (70 + 60 * expf(-t * 30)) * t) * expf(-t * 18); return thud * 1.2f + a * expf(-t * 12) * 3 + n() * expf(-t * 80) * 0.3f; });
        a = 0; make(S_DIG2, 0.35f, [&](float t) { float ring = (sinf(2 * PI * 1870 * t) + 0.6f * sinf(2 * PI * 2630 * t)) * expf(-t * 25); float x = n(); a += (x - a) * 0.15f; return ring * 0.5f + a * expf(-t * 9) * 2.5f + sinf(2 * PI * 90 * t) * expf(-t * 25); });
        make(S_COIN, 0.5f, [&](float t) { float f = t < 0.07f ? 1318.5f : 1975.5f; float u = t < 0.07f ? t : t - 0.07f; return (sinf(2 * PI * f * t) + 0.4f * sinf(2 * PI * f * 2.76f * t)) * expf(-u * 9); });
        a = 0; make(S_BUILD, 0.6f, [&](float t) { float s = 0; for (int k = 0; k < 3; k++) { float u = t - k * 0.12f; if (u < 0) continue; s += (sinf(2 * PI * 420 * u) + 0.7f * sinf(2 * PI * 1130 * u) + 0.4f * sinf(2 * PI * 1960 * u)) * expf(-u * 22) + n() * expf(-u * 150) * 0.5f; } return s; });
        make(S_HIRE, 0.3f, [&](float t) { float f = t < 0.12f ? 880.0f : 1320.0f; return sinf(2 * PI * f * t + 0.5f * sinf(2 * PI * 6 * t)) * tmin(1.0f, t * 60) * expf(-fmodf(t, 0.12f) * 6) * 0.6f; });
        make(S_TECH, 1.0f, [&](float t) { static const float NT[3] = { 76, 79, 84 }; float s = 0; for (int k = 0; k < 3; k++) { float u = t - k * 0.09f; if (u < 0) continue; float f = mtof(NT[k]); s += (sinf(2 * PI * f * u) + 0.3f * sinf(2 * PI * f * 2.01f * u)) * expf(-u * 4); } return s; });
        a = 0; make(S_ERR, 0.18f, [&](float t) { a += 110.0f / RATE; float sq = fmodf(a, 1.0f) < 0.5f ? 1.0f : -1.0f; return sq * expf(-t * 12); });
        make(S_CLICK, 0.04f, [&](float t) { return sinf(2 * PI * 1600 * t) * expf(-t * 120); });
        make(S_UNLOCK, 0.9f, [&](float t) { float s = 0; for (int k = 0; k < 4; k++) { float u = t - k * 0.07f; if (u < 0) continue; float f = mtof(67.0f + k * 4 - (k == 3 ? 1 : 0)); s += sinf(2 * PI * f * u) * expf(-u * 5); } return s; });
        make(S_FANFARE, 1.8f, [&](float t) { static const float NT[5] = { 60, 64, 67, 72, 76 }; float s = 0; for (int k = 0; k < 5; k++) { float u = t - k * 0.1f; if (u < 0) continue; float f = mtof(NT[k]); float sq = fmodf(f * u, 1.0f) < 0.3f ? 1.0f : -0.4f; s += (sq * 0.3f + sinf(2 * PI * f * u)) * expf(-u * (k == 4 ? 1.8f : 5)); } return s; });
        make(I_PICK, 0.25f, [&](float t) { return (sinf(2 * PI * 2350 * t) + 0.7f * sinf(2 * PI * 3410 * t) + 0.4f * sinf(2 * PI * 5020 * t)) * expf(-t * 40) + n() * expf(-t * 200) * 0.6f; });
        a = b = 0; make(I_THUMP, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.02f; return sinf(2 * PI * (48 + 30 * expf(-t * 20)) * t) * expf(-t * 9) + a * expf(-t * 6) * 4; });
        { int L = 400; std::vector<float> dl(L); float p = 0; for (int i = 0; i < L; i++) { p += (n() - p) * 0.5f; dl[i] = p; } int idx = 0;
          make(I_PLUCK, 2.0f, [&](float t) { int j = (idx + 1) % L; float y = dl[idx]; dl[idx] = (dl[idx] + dl[j]) * 0.4993f; idx = j; return y * (1 + 0.5f * expf(-t * 20)); }); }
        make(I_BELL, 2.5f, [&](float t) { float f = 220; return (sinf(2 * PI * f * t) + 0.6f * sinf(2 * PI * f * 2.76f * t) * expf(-t * 2) + 0.4f * sinf(2 * PI * f * 5.4f * t) * expf(-t * 4) + 0.25f * sinf(2 * PI * f * 8.9f * t) * expf(-t * 7)) * tmin(1.0f, t * 500) * expf(-t * 1.6f); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    // a slow pentatonic work-song in D minor: bass plucks on the beat, a rail bell now and then
    void sequence() {
        double end = musT + (double)N / RATE; const float SL = 0.42f;
        while (nextT < end) {
            float dly = (float)(nextT - musT); if (dly < 0) dly = 0; int bar = step / 8, s = step % 8; float mv = musicVol;
            static const int ROOT[4] = { 0, -2, -4, -5 }; int rt = 50 + ROOT[(bar / 2) % 4];
            if (mv > 0.001f) {
                if (s == 0 || s == 3 || s == 6) addLocked(I_PLUCK, 0.22f * mv, 0.18f * mv, mtof((float)(rt - 12 + (s == 3 ? 7 : 0))) / mtof(43), dly);
                if (s == 4) addLocked(I_THUMP, 0.12f * mv, 0.12f * mv, 1, dly);
                static const int SC[5] = { 0, 3, 5, 7, 10 }; float h = hashf(step, bar % 16, 31);
                if ((s % 2 == 0 && h < 0.3f) || (s == 0 && h < 0.7f)) { int d = (int)(hashf(step, 7, 32) * 5); addLocked(I_BELL, 0.07f * mv, 0.09f * mv, mtof((float)(rt + 12 + SC[d])) / 220.0f, dly); }
            }
            step++; nextT = musT + dly + SL * ((step % 2) ? 1.08f : 0.92f);
        }
        musT = end;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        EnterCriticalSection(&cs); sequence();
        // the bed: random pick strikes and machine thumps, as frequent as the game says
        float pr = pickRate * (float)N / RATE, tr = thumpRate * (float)N / RATE;
        if (rnd01(r) < pr) { float pan = rnd01(r) * 1.4f - 0.7f; float g = 0.03f + 0.03f * rnd01(r); addLocked(I_PICK, g * (1 - pan) * 0.8f, g * (1 + pan) * 0.8f, 0.8f + 0.4f * rnd01(r), rnd01(r) * 0.01f); }
        if (rnd01(r) < tr) { float g = 0.05f; addLocked(I_THUMP, g, g, 0.8f + 0.3f * rnd01(r), 0); }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) { rumPh += 1.0f / RATE; float y = n(); rum1 += (y - rum1) * 0.004f; rum2 += (rum1 - rum2) * 0.01f; float rm = rum2 * 6 * (0.6f + 0.4f * sinf(rumPh * 0.3f)); m[i * 2] = rm * 0.25f; m[i * 2 + 1] = rm * 0.22f; }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol, float mus) {
        ok = false; volume = vol; musicVol = mus; quit = false; pickRate = thumpRate = 0; rum1 = rum2 = rumPh = 0; musT = nextT = 0; step = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void addLocked(int id, float l, float rr, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 64) voices.push_back(v); }
    void play(int id, float g, float rate = 1) { if (!ok) return; EnterCriticalSection(&cs); addLocked(id, g, g, rate, 0); LeaveCriticalSection(&cs); }
};

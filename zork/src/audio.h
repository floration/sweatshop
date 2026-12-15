// audio.h - every sound is synthesised at startup and mixed on a waveOut thread. Under the effects burns the fire: a
// low breathy roar and crackling pops, louder as the fire grows. Over it, slow campfire guitar (plucked strings, a
// Karplus-Strong model) walks round A minor, with a soft hummed pad and, now and then, a zork calling from the dark.
#pragma once
#include "base.h"
#include "game.h"
#include <windows.h>
#include <mmsystem.h>

enum { I_POP = S_COUNT, I_PLUCK, I_HUM, I_CHIRP, N_SND };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[N_SND]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok;
    volatile float volume, musicVol, fire, popRate; u32 r; float lp1, lp2, ph; double musT, nextT; int step;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f) * tmin(1.0f, i / 20.0f); snd[id][i] *= e / pk; } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void pluck(int id, float f0, float secs, float bright) {
        int L = (int)(RATE / f0); std::vector<float> dl(L); float p = 0; for (int i = 0; i < L; i++) { p += (n() - p) * bright; dl[i] = p; } int idx = 0;
        make(id, secs, [&](float t) { int j = (idx + 1) % L; float y = dl[idx]; dl[idx] = (dl[idx] + dl[j]) * 0.4985f; idx = j; return y * (1 + 0.6f * expf(-t * 30)); });
    }
    void synth() {
        r = 777; float a = 0, b = 0, ph1 = 0, ph2 = 0;
        make(S_CLICK, 0.035f, [&](float t) { return sinf(2 * PI * 1900 * t) * expf(-t * 140); });
        a = 0; make(S_STOKE, 0.45f, [&](float t) { float x = n(); float k = 0.02f + 0.25f * tmin(1.0f, t * 6); a += (x - a) * k; float env = tmin(1.0f, t * 30) * expf(-t * 7); return a * env * 2.5f + sinf(2 * PI * (90 - 40 * t) * t) * expf(-t * 14) * 0.6f; });
        ph1 = 0; make(S_TAME, 0.42f, [&](float t) { float f = 700 + 900 * tmin(1.0f, t * 5) - 200 * tmax(0.0f, t - 0.25f) * 4; ph1 += f / RATE; float trem = 0.6f + 0.4f * sinf(2 * PI * 32 * t); return sinf(2 * PI * ph1) * trem * tmin(1.0f, t * 80) * expf(-t * 5) + 0.25f * sinf(4 * PI * ph1) * expf(-t * 9); });
        a = 0; make(S_CHOP, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return (sinf(2 * PI * 330 * t) * 0.8f + sinf(2 * PI * 205 * t)) * expf(-t * 28) + a * expf(-t * 60) * 2; });
        a = 0; make(S_BUILD, 0.5f, [&](float t) { float s = 0; for (int k = 0; k < 2; k++) { float u = t - k * 0.13f; if (u < 0) continue; s += (sinf(2 * PI * 140 * u) + 0.5f * sinf(2 * PI * 260 * u)) * expf(-u * 22) + n() * expf(-u * 120) * 0.4f; } return s; });
        make(S_IDEA, 1.3f, [&](float t) { static const float NT[3] = { 81, 88, 93 }; float s = 0; for (int k = 0; k < 3; k++) { float u = t - k * 0.08f; if (u < 0) continue; float f = mtof(NT[k]); s += (sinf(2 * PI * f * u) + 0.3f * sinf(2 * PI * f * 2.76f * u) * expf(-u * 6)) * expf(-u * 3); } return s; });
        a = 0; make(S_ERR, 0.14f, [&](float t) { a += 95.0f / RATE; float sq = fmodf(a, 1.0f) < 0.5f ? 1.0f : -1.0f; return sq * expf(-t * 16) * 0.6f; });
        make(S_FIND, 0.9f, [&](float t) { static const float NT[5] = { 84, 88, 91, 96, 100 }; float s = 0; for (int k = 0; k < 5; k++) { float u = t - k * 0.055f; if (u < 0) continue; float f = mtof(NT[k]); s += sinf(2 * PI * f * u) * expf(-u * 6); } return s; });
        ph1 = 0; make(S_STEAL, 0.5f, [&](float t) { int k = (int)(t / 0.12f); float u = t - k * 0.12f; if (k > 2) return 0.0f; float f = 1500 - u * 5000 - k * 120; ph1 += f / RATE; return sinf(2 * PI * ph1) * tmin(1.0f, u * 200) * expf(-u * 25); });
        a = b = 0; ph1 = ph2 = 0; make(S_LOFT, 3.2f, [&](float t) { static const float NT[4] = { 57, 64, 69, 76 }; float s = 0; for (int k = 0; k < 4; k++) { float f = mtof(NT[k] + 12 * smooth(0.0f, 2.5f, t)); s += sinf(2 * PI * f * t + k) * 0.25f; } float x = n(); a += (x - a) * (0.02f + 0.2f * smooth(0, 1.2f, t)); return s * smooth(0, 1.0f, t) * (1 - smooth(1.8f, 3.2f, t)) + a * 3 * sinf(PI * clampf(t / 1.6f, 0, 1)); });
        make(S_OBELISK, 4.0f, [&](float t) { float f = 55; return (sinf(2 * PI * f * t) + 0.7f * sinf(2 * PI * f * 2.01f * t) * expf(-t * 0.8f) + 0.5f * sinf(2 * PI * f * 2.92f * t) * expf(-t * 1.5f) + 0.3f * sinf(2 * PI * f * 4.2f * t) * expf(-t * 2.5f)) * tmin(1.0f, t * 200) * expf(-t * 0.9f); });
        ph1 = 0; make(S_SHOO, 0.2f, [&](float t) { float f = 1800 - t * 4000; ph1 += f / RATE; return sinf(2 * PI * ph1) * expf(-t * 14); });
        a = 0; make(I_POP, 0.06f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (x - a) * expf(-t * 160) + sinf(2 * PI * 900 * t) * expf(-t * 90) * 0.3f; });
        pluck(I_PLUCK, 110.0f, 3.0f, 0.55f);
        ph1 = 0; make(I_HUM, 4.0f, [&](float t) { float f = 220; float v = 0; for (int k = 1; k <= 4; k++) v += sinf(2 * PI * f * k * t + sinf(2 * PI * 4.5f * t) * 0.1f * k) / (k * k); return v * smooth(0, 1.2f, t) * (1 - smooth(2.4f, 4.0f, t)); });
        ph1 = 0; make(I_CHIRP, 0.5f, [&](float t) { float f = 1100 + 500 * sinf(t * 24) + 300 * t; ph1 += f / RATE; return sinf(2 * PI * ph1) * tmin(1.0f, t * 60) * expf(-t * 7); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    // campfire guitar: Am - F - C - G, a broken chord each bar in 6/8, with a hum on the first beat now and then
    void sequence() {
        double end = musT + (double)N / RATE; const float SL = 0.27f;
        static const int CH[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 48, 55, 64 }, { 55, 59, 62 } }; static const int BASS[4] = { 45, 41, 48, 43 };
        while (nextT < end) {
            float dly = (float)(nextT - musT); if (dly < 0) dly = 0; int bar = step / 6, s = step % 6; int c = (bar / 2) % 4; float mv = musicVol;
            if (mv > 0.001f) {
                float pan = 0.15f * sinf(step * 0.9f);
                if (s == 0) addLocked(I_PLUCK, 0.2f * mv, 0.2f * mv, mtof((float)BASS[c]) / 110.0f, dly);
                static const int PAT[6] = { -1, 0, 1, 2, 1, 0 }; int k = PAT[s]; float h = hashf(bar, s, 5);
                if (k >= 0 && (h < 0.85f || s == 1)) { int note = CH[c][k] + (bar % 8 >= 6 && s == 3 ? 12 : 0); float g = 0.10f * mv * (0.8f + 0.4f * h); addLocked(I_PLUCK, g * (1 - pan), g * (1 + pan), mtof((float)note) / 110.0f, dly + h * 0.015f); }
                if (s == 0 && bar % 4 == 0 && hashf(bar, 9, 6) < 0.6f) { float g = 0.035f * mv; addLocked(I_HUM, g, g, mtof((float)CH[c][2]) / 220.0f, dly); }
                if (s == 3 && hashf(bar, 3, 7) < 0.12f) { float p2 = hashf(bar, 4, 7) * 1.6f - 0.8f; float g = 0.025f * mv; addLocked(I_CHIRP, g * (1 - p2), g * (1 + p2), 0.8f + hashf(bar, 5, 7) * 0.5f, dly); }
            }
            step++; nextT = musT + dly + SL * ((step % 2) ? 1.05f : 0.95f);
        }
        musT = end;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        EnterCriticalSection(&cs); sequence();
        float pr = popRate * (float)N / RATE; while (pr > 0) { if (rnd01(r) < tmin(1.0f, pr)) { float pan = rnd01(r) * 0.8f - 0.4f; float g = (0.04f + 0.08f * rnd01(r)) * fire; addLocked(I_POP, g * (1 - pan), g * (1 + pan), 0.6f + 0.9f * rnd01(r), rnd01(r) * (float)N / RATE); } pr -= 1; }
        LeaveCriticalSection(&cs);
        float fv = fire; for (int i = 0; i < N; i++) { ph += 1.0f / RATE; float y = n(); lp1 += (y - lp1) * 0.03f; lp2 += (lp1 - lp2) * 0.05f; float br = 0.7f + 0.3f * sinf(ph * 1.7f) * sinf(ph * 0.63f); float v = lp2 * 3.2f * fv * br; m[i * 2] = v; m[i * 2 + 1] = v * 0.92f; }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol, float mus) {
        ok = false; volume = vol; musicVol = mus; quit = false; fire = 0.5f; popRate = 3; lp1 = lp2 = ph = 0; musT = nextT = 0; step = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void addLocked(int id, float l, float rr, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 64) voices.push_back(v); }
    void play(int id, float g, float rate = 1) { if (!ok) return; EnterCriticalSection(&cs); addLocked(id, g, g, rate, 0); LeaveCriticalSection(&cs); }
};

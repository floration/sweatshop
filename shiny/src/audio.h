// audio.h - every sound is synthesized at startup; tools that run (torch, lap, buff, steam, laser, saw) are live loops whose
// loudness the game sets each frame; a slow music-box waltz is sequenced in the mixer. waveOut, no libraries.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CLICK, S_TICK, S_PAGE, S_HAMMER, S_SNAP, S_CLINK, S_POP, S_FLOW, S_CASH, S_BELL, S_GOOD, S_FINE, S_POOR, S_DROP, S_ZAP, S_SPARK, I_BOX, I_BASS, I_PAD, S_COUNT };
enum Loop { L_TORCH, L_GRIND, L_BUFF, L_STEAM, L_LASER, L_SAW, L_POUR, L_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, musicVol; u32 r;
    volatile float loop[L_COUNT], pitch[L_COUNT]; float lg[L_COUNT], lp[L_COUNT][3], ph[L_COUNT]; double musT, nextT; int stepN;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) snd[id][i] *= tmin(1.0f, (m - i) / 300.0f) / pk; }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    static float si(float f, float t) { return sinf(TAU * f * t); }
    void synth() {
        r = 777; float a = 0;
        make(S_CLICK, .07f, [&](float t) { return si(1250, t) * expf(-t * 90) + n() * expf(-t * 500) * .4f; }); make(S_TICK, .03f, [&](float t) { return si(2600, t) * expf(-t * 220); });
        a = 0; make(S_PAGE, .3f, [&](float t) { a += (n() - a) * (.2f + t); return a * sinf(PI * t / .3f) * (.6f + .4f * si(23, t)); });
        make(S_HAMMER, .7f, [&](float t) { return (si(1710, t) * .6f + si(2890, t) * .5f + si(4630, t) * .3f + si(612, t) * .4f) * expf(-t * 11) + n() * expf(-t * 260); });
        make(S_SNAP, .4f, [&](float t) { return n() * expf(-t * 120) * 1.4f + (si(3300, t) + si(5170, t) * .6f) * expf(-t * 16) * .5f; }); make(S_CLINK, .5f, [&](float t) { return (si(4180, t) + si(6720, t) * .5f + si(2410, t) * .4f) * expf(-t * 15); });
        make(S_POP, .15f, [&](float t) { return si(420 + 900 * t, t) * expf(-t * 35); }); make(S_FLOW, 1.1f, [&](float t) { return (si(880, t) + si(1318.5f, t) * smooth(.05f, .1f, t) + si(1760, t) * smooth(.12f, .18f, t)) * expf(-t * 4); });
        make(S_CASH, .8f, [&](float t) { float s = n() * expf(-t * 90) * .7f; for (int k = 0; k < 5; k++) { float q = t - .07f - k * .045f; if (q > 0) s += si(3100.f + 430 * k, q) * expf(-q * 14) * .5f; } return s; });
        make(S_BELL, 1.6f, [&](float t) { auto b = [&](float q) { return q < 0 ? 0.f : (si(2093, q) + .5f * si(4310, q) + .25f * si(6700, q)) * expf(-q * 5); }; return b(t) + .7f * b(t - .16f); });
        make(S_GOOD, 1.4f, [&](float t) { static const float K[4] = { 76, 80, 83, 88 }; float s = 0; for (int k = 0; k < 4; k++) { float q = t - k * .08f; if (q > 0) s += (si(mtof(K[k]), q) + .3f * si(mtof(K[k]) * 3, q) * expf(-q * 12)) * expf(-q * 4.5f); } return s; });
        make(S_FINE, .8f, [&](float t) { float s = 0; for (int k = 0; k < 2; k++) { float q = t - k * .1f; if (q > 0) s += si(mtof(76.f + k * 5), q) * expf(-q * 6); } return s; }); make(S_POOR, .8f, [&](float t) { float s = 0; for (int k = 0; k < 2; k++) { float q = t - k * .14f; if (q > 0) s += si(mtof(64.f - k * 3), q) * expf(-q * 6); } return s; });
        make(S_DROP, .25f, [&](float t) { return si(900, t) * expf(-t * 40) + (t > .06f ? si(1300, t - .06f) * expf(-(t - .06f) * 60) * .6f : 0); }); make(S_ZAP, .12f, [&](float t) { return (n() * .5f + si(1900 - 6000 * t, t)) * expf(-t * 45); }); make(S_SPARK, .06f, [&](float t) { return n() * expf(-t * 140); });
        make(I_BOX, 2.4f, [&](float t) { return (si(440, t) + .35f * si(1320, t) * expf(-t * 7) + .18f * si(2790, t) * expf(-t * 16)) * tmin(1.f, t * 600) * expf(-t * 2.3f); });
        make(I_BASS, 1.6f, [&](float t) { return (si(110, t) + .3f * si(220, t)) * tmin(1.f, t * 120) * expf(-t * 2.4f); }); make(I_PAD, 3.2f, [&](float t) { return (si(220, t) + si(220.9f, t) + .4f * si(440.7f, t)) * sinf(PI * t / 3.2f); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void note(int id, float midi, float base, float g, float delay, float pan = 0) { float k = g * musicVol; if (k > .002f) push(id, k * (1 - pan), k * (1 + pan), mtof(midi) / mtof(base), delay); }
    void step(int st, float d) {   // a waltz in D: three beats of two steps, sixteen bars, the tune varies on each pass
        static const int ROOT[16] = { 0, 0, -3, -3, 5, 5, 7, 7, 0, -5, -3, 2, 5, 7, 0, 0 }; static const int MINOR[16] = { 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0 };
        int bar = (st / 6) % 16, s = st % 6, pass = st / 96; int rt = ROOT[bar], key = 62; int ch[3] = { rt, rt + (MINOR[bar] ? 3 : 4), rt + 7 };
        if (s == 0) { note(I_BASS, (float)key - 12 + rt - (rt > 4 ? 12 : 0), 45, .34f, d); if (bar % 2 == 0) for (int k = 0; k < 3; k++) note(I_PAD, (float)key - 12 + ch[k], 57, .035f, d, (k - 1) * .5f); }
        if (s == 2 || s == 4) for (int k = 0; k < 3; k++) note(I_BOX, (float)key + ch[k], 69, .045f, d + k * .014f, -.35f);
        static const int SC[7] = { 0, 2, 4, 5, 7, 9, 11 }; float h = hashf(bar * 6 + s, pass % 4, 91); bool play = s == 0 ? h < .9f : s % 2 == 0 ? h < .6f : h < .22f; if (!play || (pass % 4 == 3 && bar < 8)) return;
        int nt = s == 0 ? ch[(int)(hashf(bar, pass % 4, 12) * 3)] : SC[(int)(hashf(bar * 6 + s, pass % 4, 55) * 7)]; note(I_BOX, (float)key + 12 + nt, 69, .13f, d, .25f);
    }
    float lpf(float& s, float x, float k) { s += (x - s) * k; return s; }
    float loopSample(int k, float p) {
        float x = n(); float* q = lp[k]; float dt = p / RATE;
        switch (k) {
        case L_TORCH: { float a = lpf(q[0], x, .09f), b = lpf(q[1], a, .012f); lpf(q[2], x, .0006f); return (a - b) * (1.2f + 14 * q[2]) * 1.6f; }
        case L_GRIND: { ph[k] += 210 * dt; float a = lpf(q[0], x, .5f), b = lpf(q[1], a, .18f); return (a - b) * (.8f + .3f * sinf(TAU * ph[k])) + .10f * sinf(TAU * ph[k] * 3); }
        case L_BUFF: { ph[k] += 88 * dt; float s = 2 * (ph[k] - floorf(ph[k])) - 1; return lpf(q[0], s, .06f) * .6f + lpf(q[1], x, .10f) * .5f; }
        case L_STEAM: { float a = lpf(q[0], x, .65f), b = lpf(q[1], a, .22f); return (a - b) * 1.3f; }
        case L_LASER: { ph[k] += 122 * dt; float s = fmodf(ph[k], 1.f) < .12f ? 1.f : 0.f; return s * (x * .7f + .3f) + .05f * sinf(TAU * ph[k] * 9); }
        case L_SAW: { ph[k] += 760 * dt; float a = lpf(q[0], x, .7f), b = lpf(q[1], a, .3f); return (a - b) * (.6f + .5f * sinf(TAU * ph[k] * .13f)) + .12f * sinf(TAU * ph[k]); }
        default: { ph[k] += 130 * dt; float a = lpf(q[0], x, .04f); return a * 2.2f + .12f * sinf(TAU * ph[k] * (1 + a)); }
        }
    }
    void mixInto(short* o) {
        static float m[N * 2]; memset(m, 0, sizeof m); EnterCriticalSection(&cs);
        double end = musT + (double)N / RATE; while (nextT < end) { step(stepN++, tmax(0.f, (float)(nextT - musT))); nextT += .27; } musT = end;
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = tmin(v.delay, N); v.delay -= i; bool done = false; for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float f = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * f; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int k = 0; k < L_COUNT; k++) { float g = loop[k], p = pitch[k]; if (g < .001f && lg[k] < .001f) continue; for (int i = 0; i < N; i++) { lg[k] += (g - lg[k]) * .0012f; float x = loopSample(k, p) * lg[k]; m[i * 2] += x; m[i * 2 + 1] += x; } }
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; o[i] = (short)(clampf(x / (1 + fabsf(x) * .5f) * 1.2f, -1, 1) * 32000); }
    }
    void reset(float vol, float mus) { ok = false; volume = vol; musicVol = mus; quit = false; for (int k = 0; k < L_COUNT; k++) { loop[k] = 0; pitch[k] = 1; lg[k] = ph[k] = lp[k][0] = lp[k][1] = lp[k][2] = 0; } musT = 0; nextT = 1; stepN = 0; InitializeCriticalSection(&cs); synth(); }
    void init(float vol, float mus) {
        reset(vol, mus); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void push(int id, float l, float rr, float rate, float delay) { Voice v = { &snd[id], 0, rate, l, rr, (int)(delay * RATE) }; if (voices.size() < 64) voices.push_back(v); }
    void play(int id, float g, float rate = 1) { if (!ok) return; EnterCriticalSection(&cs); push(id, g, g, rate, 0); LeaveCriticalSection(&cs); }
};

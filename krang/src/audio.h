// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
// Under it all: the sea, and a slow marimba that picks notes from a pentatonic scale.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_STEP, S_PUSH, S_BUMP, S_TURN, S_SPLASH, S_UNDO, S_RESET, S_LIT, S_DARK, S_SOLVE, S_ENTER, S_RISE, S_UI, S_END, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    struct Tone { float f, ph, amp, dec, pan; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; Tone tones[24]; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2];
    HANDLE ev, th; volatile bool quit; bool ok; u32 rs; float s1, s2, swell, revL[4410], revR[3970]; int rl, rr; double clock, nextNote; int chord, step; volatile float musicOn;

    float n() { return rnd01(rs) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) snd[id][i] *= tmin(1.0f, (m - i) / 300.0f) / pk;
    }
    void synth() {
        rs = 12345; float a = 0, b = 0; auto S = [](float f, float t) { return sinf(2 * PI * f * t); };
        make(S_STEP, .09f, [&](float t) { a += (n() - a) * .25f; return a * expf(-t * 60) + S(90, t) * expf(-t * 50) * .6f; }); a = 0;
        make(S_PUSH, .22f, [&](float t) { float x = n(); a += (x - a) * .35f; b += (a - b) * .2f; return (a - b) * (1 - t / .22f) * (0.7f + 0.3f * S(37, t)) + S(70, t) * expf(-t * 25) * .5f; }); a = b = 0;
        make(S_BUMP, .14f, [&](float t) { a += (n() - a) * .1f; return a * expf(-t * 40) + S(65, t) * expf(-t * 35); }); a = 0;
        make(S_TURN, .25f, [&](float t) { return (n() * .5f + S(1800, t)) * expf(-t * 90) + (n() * .4f + S(1300, t)) * expf(-fmaxf(0, t - .09f) * 90) * (t > .09f) + S(220, t) * expf(-t * 20) * .3f; });
        make(S_SPLASH, .9f, [&](float t) { float x = n(); a += (x - a) * (.05f + .4f * expf(-t * 10)); float bub = S(600 + 500 * sinf(t * 31) , t) * .15f * expf(-t * 5) * (sinf(t * 80) > .6f); return a * expf(-t * 5) * 1.5f + bub + S(55, t) * expf(-t * 12); }); a = 0;
        make(S_UNDO, .18f, [&](float t) { return S(700 - 2200 * t, t) * expf(-t * 12) * .6f; });
        make(S_RESET, .6f, [&](float t) { float x = n(); a += (x - a) * (.02f + .25f * t); return a * sinf(PI * t / .6f) * 1.4f; }); a = 0;
        make(S_LIT, 1.4f, [&](float t) { return (S(1046.5f, t) + .5f * S(2093, t) * expf(-t * 6) + .25f * S(3140, t) * expf(-t * 9)) * expf(-t * 3) * tmin(1.0f, t * 400); });
        make(S_DARK, .5f, [&](float t) { return (S(330, t) + .6f * S(311, t)) * expf(-t * 7) * tmin(1.0f, t * 400); });
        make(S_SOLVE, 2.6f, [&](float t) { const float ns[5] = { 523.3f, 659.3f, 784.0f, 1046.5f, 1318.5f }; float s = 0; for (int i = 0; i < 5; i++) { float u = t - i * .11f; if (u > 0) s += (S(ns[i], u) + .3f * S(ns[i] * 2, u)) * expf(-u * 2.2f); } return s; });
        make(S_ENTER, .7f, [&](float t) { float x = n(); a += (x - a) * (.03f + .3f * t); return a * sinf(PI * t / .7f) + S(200 + 500 * t * t, t) * .3f * sinf(PI * t / .7f); }); a = 0;
        make(S_RISE, 2.2f, [&](float t) { float x = n(); a += (x - a) * .02f; b += (x - b) * .1f; float e = sinf(PI * tmin(1.0f, t / 2.2f)); return (a * 3 + b * .4f * (sinf(t * 23) > 0)) * e + S(45 + 8 * t, t) * e * .6f; }); a = b = 0;
        make(S_UI, .06f, [&](float t) { return S(880, t) * expf(-t * 60); });
        make(S_END, 5.0f, [&](float t) { const float ns[4] = { 261.6f, 392.0f, 523.3f, 659.3f }; float s = 0; for (int i = 0; i < 4; i++) { float u = t - i * .35f; if (u > 0) s += (S(ns[i], u) + .4f * S(ns[i] * 1.5f, u) + .2f * S(ns[i] * 2, u)) * expf(-u * .9f); } return s; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void note(float f, float amp, float dec, float pan) { for (Tone& t : tones) if (t.amp < 1e-4f) { t.f = f; t.ph = 0; t.amp = amp; t.dec = dec; t.pan = pan; return; } }
    void music() {
        // a slow walk through four chords; notes land on an eighth grid at 84 bpm and are often left out
        static const int chords[4][4] = { { 0, 4, 7, 11 }, { 9, 12, 16, 19 }, { 5, 9, 12, 16 }, { 7, 11, 14, 17 } };
        static const int scale[7] = { 0, 2, 4, 7, 9, 12, 14 };
        double beat = 60.0 / 84 / 2; if (clock < nextNote) return; nextNote += beat; step++;
        if (step % 16 == 0) { chord = (chord + 1) & 3; note(130.81f * powf(2, chords[chord][0] / 12.0f), .10f, 1.2f, 0); }
        float r = rnd01(rs); if (r < 0.42f) { int k = (rnd32(rs) >> 4) % 7; int semi = (r < 0.2f) ? chords[chord][(rnd32(rs) >> 3) & 3] : scale[k]; float f = 261.63f * powf(2, semi / 12.0f); note(f, .055f + .03f * rnd01(rs), 3.2f, n() * .6f); }
    }
    void mixInto(short* o) {
        static float m[N * 2]; float mo = musicOn;
        for (int i = 0; i < N; i++) {
            clock += 1.0 / RATE; if (mo > 0) music();
            float x = n(); swell = 0.5f + 0.5f * sinf((float)clock * 0.45f) * sinf((float)clock * 0.17f + 1); s1 += (x - s1) * (0.008f + 0.02f * swell); s2 += (s1 - s2) * 0.05f;
            float sea = (s1 - s2 * 0.6f) * (0.5f + 0.9f * swell) * 0.9f;
            float ml = sea, mr = sea * 0.9f + (s1 - s2) * 0.1f;
            for (Tone& t : tones) { if (t.amp < 1e-4f) continue; t.ph += t.f / RATE; if (t.ph > 1) t.ph -= 1; float s = sinf(2 * PI * t.ph) + 0.18f * sinf(4 * PI * t.ph) + 0.06f * sinf(6 * PI * t.ph); s *= t.amp * mo; t.amp *= 1 - t.dec / RATE; ml += s * (1 - t.pan) * 0.8f; mr += s * (1 + t.pan) * 0.8f; }
            m[i * 2] = ml; m[i * 2 + 1] = mr;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) {   // a little room so the chimes ring
            float l = m[i * 2], r = m[i * 2 + 1]; float el = revL[rl], er = revR[rr]; revL[rl] = l * 0.35f + er * 0.55f; revR[rr] = r * 0.35f + el * 0.55f; rl = (rl + 1) % 4410; rr = (rr + 1) % 3970;
            l += el * 0.4f; r += er * 0.4f; l = l / (1 + fabsf(l) * 0.5f); r = r / (1 + fabsf(r) * 0.5f);
            o[i * 2] = (short)(clampf(l, -1, 1) * 30000); o[i * 2 + 1] = (short)(clampf(r, -1, 1) * 30000);
        }
    }
    void init() {
        ok = false; quit = false; s1 = s2 = 0; swell = 0; rl = rr = 0; clock = 0; nextNote = 1; chord = 0; step = 0; musicOn = 1; memset(tones, 0, sizeof tones); memset(revL, 0, sizeof revL); memset(revR, 0, sizeof revR);
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = 1, float rate = 1, float pan = 0) {
        if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = gain * (1 - pan) * 0.7f; v.r = gain * (1 + pan) * 0.7f;
        EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs);
    }
};

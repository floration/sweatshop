// audio.h - every sound is synthesized: effects at startup, the music and the murmur of the crowd live in the mixer thread (waveOut).
#pragma once
#include "sim.h"
#include <windows.h>
#include <mmsystem.h>

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r;
    volatile float volSfx = 0.8f, volMus = 0.6f, crowd = 0; volatile int mood = 0;   // mood 0 menu, 1 open, 2 evening, 3 auction
    float mv = 0, cr = 0; double beat = 0; int lastStep = -1; struct Note { double t; float f, a, pan, d; int k; } nt[24] = {}; int nn = 0; std::vector<float> dl, dr; size_t dp = 0, dq = 0; float b1 = 0, b2 = 0, b3 = 0, b4 = 0, sw = 0; int mel = 4;

    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 20.0f) / pk; }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0; auto bell = [&](float t, float f, float d) { return t < 0 ? 0.0f : (sinf(T * f * t) + 0.4f * sinf(T * f * 2.76f * t) * expf(-t * 9) + 0.2f * sinf(T * f * 5.4f * t) * expf(-t * 20)) * expf(-t * d) * tmin(1.0f, t * 400); };
        auto wood = [&](float t, float f, float d) { return t < 0 ? 0.0f : (sinf(T * f * t) + 0.5f * sinf(T * f * 2.4f * t) * expf(-t * 40)) * expf(-t * d) * tmin(1.0f, t * 800); }; auto brass = [&](float t, float f, float l) { if (t < 0 || t > l) return 0.0f; float s = 0, e = tmin(1.0f, t * 18) * tmin(1.0f, (l - t) * 12); for (int k = 1; k < 8; k++) s += sinf(T * f * k * t) / k * powf(tmin(1.0f, t * 14 + 0.2f), (float)k * 0.5f); return s * e; };
        make(S_CLICK, 0.06f, [&](float t) { return wood(t, 900, 75); }); make(S_BACK, 0.08f, [&](float t) { return wood(t, 520, 55); }); make(S_ERR, 0.28f, [&](float t) { return wood(t, 210, 22) + wood(t - 0.11f, 160, 20); });
        make(S_COIN, 0.4f, [&](float t) { return bell(t, 2093, 14) + 0.8f * bell(t - 0.05f, 2794, 12); }); make(S_CASH, 0.8f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (x - a) * 0.5f * expf(-t * 40) + (t > 0.09f ? (x - a) * 0.4f * expf(-(t - 0.09f) * 50) : 0) + bell(t - 0.13f, 1760, 6) + 0.6f * bell(t - 0.13f, 2637, 7); });
        a = 0; make(S_PLACE, 0.35f, [&](float t) { a += (n() - a) * 0.1f; return sinf(T * (70 + 60 * expf(-t * 30)) * t) * expf(-t * 14) + a * 1.6f * expf(-t * 30) + wood(t, 320, 30) * 0.4f; }); make(S_PICK, 0.2f, [&](float t) { return wood(t, 380 + 900 * t, 18); });
        a = b = 0; make(S_SWEEP, 0.34f, [&](float t) { float x = n(); a += (x - a) * 0.35f; b += (a - b) * 0.05f; return (a - b) * sinf(PI * t / 0.34f) * (0.6f + 0.4f * sinf(t * 90)); });
        make(S_GOAL, 1.3f, [&](float t) { return bell(t, 659.3f, 5) + bell(t - 0.09f, 830.6f, 5) + bell(t - 0.18f, 987.8f, 4) + 0.6f * bell(t - 0.27f, 1318.5f, 4); });
        make(S_RANK, 2.6f, [&](float t) { static const float f[5] = { 392, 523.25f, 659.25f, 783.99f, 1046.5f }; float s = 0; for (int i = 0; i < 5; i++) s += brass(t - i * 0.14f, f[i] / 2, i == 4 ? 1.7f : 0.2f) + (i > 1 ? brass(t - 0.56f, f[i - 2] / 2, 1.7f) * 0.6f : 0); return s; });
        make(S_SETDONE, 2.4f, [&](float t) { static const float f[7] = { 523.25f, 587.3f, 659.3f, 784, 880, 1046.5f, 1318.5f }; float s = 0; for (int i = 0; i < 7; i++) s += bell(t - i * 0.075f, f[i], 2.6f); return s; });
        make(S_ALARM, 1.5f, [&](float t) { float p = fmodf(t * 26, 1.0f) / 26; return bell(p, 1480, 30) * (t < 1.2f ? 1 : 0.2f) + 0.4f * bell(p, 2210, 30); }); make(S_CATCH, 1.0f, [&](float t) { return brass(t, 392, 0.12f) + brass(t - 0.14f, 392, 0.12f) + brass(t - 0.28f, 587.3f, 0.6f); });
        make(S_GAVEL, 0.5f, [&](float t) { return wood(t, 260, 30) + wood(t - 0.17f, 250, 26) + 0.4f * n() * expf(-t * 160); }); make(S_BID, 0.25f, [&](float t) { return bell(t, 1174.7f, 18); });
        make(S_OPEN, 1.2f, [&](float t) { return bell(t, 784, 4) + bell(t - 0.22f, 1046.5f, 4); }); make(S_CLOSE, 1.5f, [&](float t) { return bell(t, 659.3f, 3.5f) + bell(t - 0.28f, 523.25f, 3) + 0.8f * bell(t - 0.56f, 392, 3); });
        a = 0; make(S_STAMP, 0.25f, [&](float t) { a += (n() - a) * 0.2f; return sinf(T * 110 * t) * expf(-t * 25) + a * 2 * expf(-t * 45); }); a = b = 0; make(S_PAPER, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.6f; b += (fabsf(sinf(t * 47)) * fabsf(sinf(t * 13)) - b) * 0.01f; return (x - a) * b * expf(-t * 4); });
        a = 0; make(S_BUILD, 0.8f, [&](float t) { float s = 0; for (int i = 0; i < 3; i++) s += wood(t - i * 0.17f, 420 - i * 30.0f, 35); return s; }); make(S_CAMERA, 0.3f, [&](float t) { return (t < 0.02f || (t > 0.09f && t < 0.12f)) ? n() : 0.0f; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void note(int semi, float a, float pan, float d, int k) { Note& q = nt[nn++ % 24]; q.t = 0; q.f = 110 * powf(2, semi / 12.0f); q.a = a; q.pan = pan; q.d = d; q.k = k; }
    // a slow waltz: a bass note, two soft chords, and a wandering clarinet-ish tune that stays on the scale
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI; static const int ROOT[8] = { 0, 5, -3, 2, 7, 0, 5, 7 }; static const bool MIN_[8] = { false, false, true, true, false, false, false, false }; static const int SC[7] = { 0, 2, 4, 5, 7, 9, 11 };
        float bpm = mood == 2 ? 78.0f : mood == 3 ? 126.0f : mood == 0 ? 88.0f : 98.0f; mv += (volMus - mv) * 0.05f; cr += (crowd - cr) * 0.03f;
        for (int i = 0; i < N; i++) {
            beat += bpm / 60.0 / RATE; int st = (int)(beat * 2), bar3 = (int)(beat / 3), c = bar3 & 7; float L = 0, R = 0;
            if (st != lastStep) { lastStep = st; int q = st % 6; int rt = ROOT[c] + (mood == 3 ? -2 : 0), th3 = MIN_[c] ? 3 : 4; if (q == 0) note(rt < 0 ? rt + 0 : rt - 12, 0.20f, 0.45f, 1.7f, 0); if (q == 2 || q == 4) { note(rt + 12, 0.05f, 0.3f, 4, 1); note(rt + 12 + th3, 0.05f, 0.5f, 4, 1); note(rt + 19, 0.045f, 0.7f, 4, 1); }
                float den = mood == 2 ? 0.28f : 0.48f; if (r.f() < (q % 2 == 0 ? den : den * 0.55f) && (bar3 % 8) != 7) { mel += r.i(5) - 2; if (mel < 0) mel = 1; if (mel > 9) mel = 8; int s = SC[mel % 7] + 12 * (mel / 7); note(24 + s, 0.085f, 0.62f, 1.9f, mood == 2 ? 1 : 2); } }
            for (Note& q : nt) if (q.a > 0.0003f) { q.t += 1.0 / RATE; float t = (float)q.t, ph = fmodf(q.f * t, 1.0f) * T, e = tmin(1.0f, t * (q.k == 2 ? 40.0f : 250.0f)) * expf(-t * q.d), s = q.k == 0 ? sinf(ph) + 0.35f * sinf(ph * 2) * expf(-t * 4) : q.k == 1 ? sinf(ph) + 0.4f * sinf(ph * 2) * expf(-t * 6) + 0.18f * sinf(ph * 4) * expf(-t * 14) : sinf(ph + 0.02f * sinf(T * 5 * t)) + 0.30f * sinf(ph * 3) + 0.10f * sinf(ph * 5); s *= e * q.a; L += s * (1 - q.pan); R += s * q.pan; if (t > 5) q.a = 0; }
            float eL = dl[dp], eR = dr[dq]; dl[dp] = L * 0.7f + eR * 0.52f; dr[dq] = R * 0.7f + eL * 0.52f; dp = (dp + 1) % dl.size(); dq = (dq + 1) % dr.size(); L = L + eL * 0.45f; R = R + eR * 0.45f;
            // the murmur: filtered noise with slow swells, more of it when the rooms are full
            float x = n(); b1 += (x - b1) * 0.09f; b2 += (b1 - b2) * 0.09f; b3 += (b2 - b3) * 0.02f; sw += (r.f() - sw) * 0.0006f; float mm = (b2 - b3) * cr * (0.5f + sw * 1.6f) * volSfx * 1.1f; m[i * 2] = L * mv * 2.2f + mm; m[i * 2 + 1] = R * mv * 2.2f + mm;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * volSfx; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * 0.4f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); dl.assign((size_t)(RATE * 0.297f), 0); dr.assign((size_t)(RATE * 0.371f), 0); r.s = 4242; synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = 0.5f, float rate = 1, float pan = 0) { if (!ok || id < 0) return; Voice v = { &snd[id], 0, rate, gain * (1 - tmax(0.0f, pan)), gain * (1 + tmin(0.0f, pan)) }; EnterCriticalSection(&cs); if (voices.size() < 28) voices.push_back(v); LeaveCriticalSection(&cs); }
};

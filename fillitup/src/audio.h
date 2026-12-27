// audio.h - every sound is synthesized: effects at startup, the music and the evening crickets live in the mixer thread (waveOut).
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
enum { S_CLICK, S_ERR, S_PICK, S_PUT, S_TURN, S_BACK, S_LIFT, S_FAIL, S_STEP, S_KEYS, S_DOOR, S_LAND, S_WIN, S_HINT, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r;
    volatile float volSfx = 0.8f, volMus = 0.55f, outside = 1;
    float mv = 0, out = 0; double beat = 0; int lastStep = -1; struct Note { double t; float f, a, pan, d; int k; } nt[32] = {}; int nn = 0; std::vector<float> dl, dr; size_t dp = 0, dq = 0; float b1 = 0, b2 = 0, hp = 0; double ct = 0; int mel = 5;

    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 20.0f) / pk; }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0, e = 0;
        auto bell = [&](float t, float f, float d) { return t < 0 ? 0.0f : (sinf(T * f * t) + 0.4f * sinf(T * f * 2.76f * t) * expf(-t * 9) + 0.2f * sinf(T * f * 5.4f * t) * expf(-t * 20)) * expf(-t * d) * tmin(1.0f, t * 400); };
        auto thud = [&](float t, float f, float d) { return t < 0 ? 0.0f : sinf(T * (f * t + f * 0.03f * (1 - expf(-t * 40)))) * expf(-t * d) * tmin(1.0f, t * 700); };
        auto rustle = [&](float cut, float body) { float x = n(); a += (x - a) * cut; b += (a - b) * body; e += (r.f() * r.f() - e) * 0.012f; return (a - b) * (0.25f + 3.5f * e); };
        make(S_CLICK, 0.05f, [&](float t) { return thud(t, 760, 80) + 0.3f * thud(t, 1900, 120); }); make(S_ERR, 0.25f, [&](float t) { return thud(t, 190, 24) + thud(t - 0.09f, 150, 22); });
        a = b = 0; make(S_PICK, 0.22f, [&](float t) { return rustle(0.7f, 0.15f) * 1.6f * sinf(PI * tmin(1.0f, t / 0.22f)) + 0.35f * thud(t, 420 + 700 * t, 26); });
        a = b = 0; make(S_PUT, 0.34f, [&](float t) { return thud(t, 112, 20) * 1.1f + 0.4f * thud(t, 250, 34) + rustle(0.6f, 0.1f) * 1.5f * expf(-t * 13); });
        a = b = 0; make(S_TURN, 0.12f, [&](float t) { return rustle(0.8f, 0.3f) * 1.4f * sinf(PI * tmin(1.0f, t / 0.12f)) + 0.12f * thud(t, 880, 50); }); a = b = 0; make(S_BACK, 0.26f, [&](float t) { return thud(t, 150, 24) + rustle(0.5f, 0.1f) * expf(-t * 16); });
        a = b = 0; make(S_LIFT, 0.8f, [&](float t) { return rustle(0.5f, 0.08f) * sinf(PI * tmin(1.0f, t / 0.8f)) * 1.5f; }); a = b = 0; make(S_FAIL, 0.9f, [&](float t) { return rustle(0.5f, 0.08f) * expf(-t * 5) + thud(t - 0.32f, 80, 12) * 1.4f + thud(t - 0.42f, 105, 16) + thud(t - 0.55f, 92, 18) * 0.7f; });
        a = b = 0; make(S_STEP, 0.16f, [&](float t) { return thud(t, 88, 40) + rustle(0.35f, 0.05f) * 0.9f * expf(-t * 34); }); make(S_KEYS, 0.55f, [&](float t) { float s = 0; static const float q[7] = { 0, 0.05f, 0.09f, 0.17f, 0.21f, 0.30f, 0.36f }; for (int i = 0; i < 7; i++) s += bell(t - q[i], 3100 + (i * 773) % 1900, 26) * (0.5f + 0.1f * (i % 4)); return s; });
        make(S_DOOR, 0.7f, [&](float t) { return thud(t, 300, 60) + 0.8f * thud(t - 0.05f, 210, 50) + 0.10f * sinf(T * (310 + 90 * sinf(t * 9)) * t) * sinf(PI * clampf((t - 0.1f) / 0.6f, 0, 1)); });
        a = b = 0; make(S_LAND, 0.5f, [&](float t) { return thud(t, 72, 13) * 1.3f + thud(t, 190, 30) * 0.5f + rustle(0.5f, 0.08f) * expf(-t * 9); });
        make(S_WIN, 2.2f, [&](float t) { static const float f[6] = { 392, 493.9f, 587.3f, 740, 880, 1174.7f }; float s = 0; for (int i = 0; i < 6; i++) s += bell(t - i * 0.085f, f[i], 2.8f); return s; }); make(S_HINT, 0.7f, [&](float t) { return bell(t, 987.8f, 7) + bell(t - 0.1f, 1318.5f, 7); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void note(int semi, float a, float pan, float d, int k) { Note& q = nt[nn++ % 32]; q.t = 0; q.f = 98 * powf(2, semi / 12.0f); q.a = a; q.pan = pan; q.d = d; q.k = k; }
    // supermarket bossa: soft electric piano on major sevenths, a round bass, and a lazy vibraphone on top
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI; static const int ROOT[8] = { 0, 0, -3, -3, 2, 2, -5, -5 }; static const int CH[8][4] = { {4,7,11,14},{4,7,11,14},{3,7,10,14},{3,7,10,14},{3,7,10,14},{3,7,10,14},{4,10,14,17},{4,9,10,14} }; static const int SC[7] = { 0, 2, 4, 6, 7, 9, 11 };
        mv += (volMus - mv) * 0.05f; out += (outside - out) * 0.02f;
        for (int i = 0; i < N; i++) {
            beat += 104 / 60.0 / RATE; int st = (int)(beat * 2), c = (st / 8) & 7; float L = 0, R = 0;
            if (st != lastStep) { lastStep = st; int q = st & 7, rt = ROOT[c]; if (q == 0) note(rt - 12, 0.22f, 0.5f, 1.6f, 0); if (q == 3) note(rt - 5, 0.13f, 0.5f, 2.2f, 0); if (q == 4) note(rt - 12, 0.16f, 0.5f, 2.0f, 0); if (q == 0 || q == 3 || q == 6) for (int k = 0; k < 4; k++) note(rt + 12 + CH[c][k], q == 0 ? 0.045f : 0.032f, 0.25f + 0.16f * k, q == 3 ? 4.5f : 2.4f, 1);
                if ((st / 64) % 3 != 2 && r.f() < (q & 1 ? 0.30f : 0.42f) && (st / 8) % 4 != 3) { mel += r.i(5) - 2; if (mel < 0) mel = 2; if (mel > 10) mel = 8; note(24 + SC[mel % 7] + 12 * (mel / 7), 0.055f, 0.62f, 1.7f, 2); } note(0, q & 1 ? 0.010f : 0.018f, 0.55f, 38, 3); }
            for (Note& q : nt) if (q.a > 0.0003f) { q.t += 1.0 / RATE; float t = (float)q.t, ph = fmodf(q.f * t, 1.0f) * T, e = tmin(1.0f, t * 220) * expf(-t * q.d), s = q.k == 0 ? sinf(ph) + 0.3f * sinf(ph * 2) * expf(-t * 5) : q.k == 1 ? sinf(ph + 0.9f * expf(-t * 7) * sinf(ph)) + 0.12f * sinf(ph * 7) * expf(-t * 25) : q.k == 2 ? (sinf(ph) + 0.22f * sinf(ph * 4) * expf(-t * 9)) * (0.85f + 0.15f * sinf(T * 5.2f * t)) : n(); s *= e * q.a; L += s * (1 - q.pan) * 1.4f; R += s * q.pan * 1.4f; if (t > 5) q.a = 0; }
            float eL = dl[dp], eR = dr[dq]; dl[dp] = L * 0.6f + eR * 0.42f; dr[dq] = R * 0.6f + eL * 0.42f; dp = (dp + 1) % dl.size(); dq = (dq + 1) % dr.size(); L += eL * 0.3f; R += eR * 0.3f;
            // crickets, and a little wind
            ct += 1.0 / RATE; float t1 = (float)fmod(ct, 1.13), t2 = (float)fmod(ct + 0.4, 1.71), cr = 0, c2 = 0; if (t1 < 0.32f) cr = sinf(T * 4300 * t1) * powf(fabsf(sinf(T * 14 * t1)), 3) * 0.010f; if (t2 < 0.4f) c2 = sinf(T * 3750 * t2) * powf(fabsf(sinf(T * 11 * t2)), 3) * 0.007f; float x = n(); b1 += (x - b1) * 0.02f; b2 += (b1 - b2) * 0.02f; float w = b2 * 0.22f * (0.6f + 0.4f * sinf((float)fmod(ct * 0.13, 1.0) * T));
            m[i * 2] = L * mv * 2.0f + (cr + w) * out * volSfx; m[i * 2 + 1] = R * mv * 2.0f + (c2 + w) * out * volSfx;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * volSfx; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * 0.4f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); dl.assign((size_t)(RATE * 0.271f), 0); dr.assign((size_t)(RATE * 0.337f), 0); r.s = 4242; synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = 0.5f, float rate = 1, float pan = 0) { if (!ok || id < 0) return; Voice v = { &snd[id], 0, rate, gain * (1 - tmax(0.0f, pan)), gain * (1 + tmin(0.0f, pan)) }; EnterCriticalSection(&cs); if (voices.size() < 28) voices.push_back(v); LeaveCriticalSection(&cs); }
};

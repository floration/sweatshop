// audio.h - all sound is synthesized: one-shots made at startup, and a hum, a hiss and a ring made live from what the craft is doing.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CLANK, S_TWANG, S_THUD, S_CLATTER, S_SPLASH, S_BAD, S_CHIME, S_BEEP, S_GO, S_WIN, S_UI, S_COUNT };
struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float g; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 991;
    volatile float humF = 60, humK = 0, hissK = 0, hissC = 0.1f, ringF = 800, ringK = 0, volume = 0.8f;      // set every frame
    float ph = 0, ph2 = 0, rp = 0, hf = 60, hk = 0, sk = 0, sc = 0.1f, rk = 0, rf = 800, n1 = 0, n2 = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class T> void make(int id, float secs, T f) { std::vector<float>& s = snd[id]; s.resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < s.size(); i++) { s[i] = f(i / (float)RATE); pk = tmax(pk, fabsf(s[i])); } for (size_t i = 0; i < s.size(); i++) s[i] *= tmin(1.0f, (s.size() - i) / 300.0f) / pk; }
    static float tone(float f, float t, float d) { return sinf(2 * PI * f * t) * expf(-t * d); }
    void synth() {
        float a = 0, b = 0; make(S_CLANK, 0.35f, [&](float t) { return tone(523, t, 16) + 0.7f * tone(1387, t, 22) + 0.5f * tone(2291, t, 30) + n() * expf(-t * 190); });
        make(S_TWANG, 0.5f, [&](float t) { float f = 190 - 60 * smooth(0, 0.3f, t); return (sinf(2 * PI * f * t) + 0.5f * sinf(4.02f * PI * f * t) + 0.3f * sinf(6.05f * PI * f * t)) * expf(-t * 9); });
        make(S_THUD, 0.4f, [&](float t) { a += (n() - a) * 0.25f; return tone(58 + 70 * expf(-t * 40), t, 13) * 1.3f + a * expf(-t * 28) * 1.8f; });
        make(S_CLATTER, 1.3f, [&](float t) { float k = 9 + 26 * t * t * 1.4f, p = fmodf(k * t, 1.0f); return (tone(1730, p / k, 60) + 0.6f * tone(3110, p / k, 80) + 0.4f * tone(4650, p / k, 90)) * (1.2f - t * 0.8f); });
        a = b = 0; make(S_SPLASH, 0.7f, [&](float t) { a += (n() - a) * 0.4f; b += (a - b) * 0.06f; return (a - b) * smooth(0, 0.02f, t) * expf(-t * 6); });
        make(S_BAD, 0.45f, [&](float t) { return tone(t < 0.16f ? 311 : 233, t, 4) + 0.3f * tone(t < 0.16f ? 622 : 466, t, 6); });
        make(S_CHIME, 0.5f, [&](float t) { return tone(1046, t, 9) + 0.4f * tone(2093, t, 14); }); make(S_BEEP, 0.16f, [&](float t) { return tone(523, t, 8) + 0.2f * tone(1569, t, 14); }); make(S_GO, 0.6f, [&](float t) { return tone(1046, t, 5) + 0.3f * tone(1568, t, 7); });
        make(S_WIN, 1.4f, [&](float t) { static const float f[4] = { 523, 659, 784, 1046 }; float s = 0; for (int i = 0; i < 4; i++) if (t > i * 0.11f) s += tone(f[i], t - i * 0.11f, 3.5f); return s; }); make(S_UI, 0.06f, [&](float t) { return tone(740, t, 55); });
    }
    void mixInto(short* o) {
        static float m[N];
        for (int i = 0; i < N; i++) {
            hf += (humF - hf) * 0.002f; hk += (humK - hk) * 0.001f; sk += (hissK - sk) * 0.001f; sc += (hissC - sc) * 0.001f; rk += (ringK - rk) * 0.002f; rf += (ringF - rf) * 0.002f; ph += hf / RATE; ph -= floorf(ph); ph2 += hf * 1.503f / RATE; ph2 -= floorf(ph2); rp += rf / RATE; rp -= floorf(rp);
            float x = n(); n1 += (x - n1) * sc; n2 += (n1 - n2) * 0.02f; float h = (fabsf(ph * 4 - 2) - 1) * 0.6f + sinf(2 * PI * ph2) * 0.3f; m[i] = h * hk + (n1 - n2) * sk + sinf(2 * PI * rp) * rk;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= v.s->size()) { done = true; break; } m[i] += (*v.s)[p] * v.g; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) { float x = m[i] * volume; x = x / (1 + fabsf(x) * 0.6f); o[i * 2] = o[i * 2 + 1] = (short)(clampf(x, -1, 1) * 30000); }
    }
    static DWORD WINAPI thread(LPVOID p) { Audio& a = *(Audio*)p; while (!a.quit) { WaitForSingleObject(a.ev, 50); for (int i = 0; i < BUFS && !a.quit; i++) if (a.hdr[i].dwFlags & WHDR_DONE) { a.mixInto(a.buf[i]); a.hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(a.dev, &a.hdr[i], sizeof(WAVEHDR)); } } return 0; }
    void init() {
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); memset(buf, 0, sizeof buf); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g, float rate = 1) { if (!ok || g < 0.01f) return; Voice v = { &snd[id], 0, rate, g }; EnterCriticalSection(&cs); if (voices.size() < 32) voices.push_back(v); LeaveCriticalSection(&cs); }
};

// audio.h - all sound is synthesized: crunches and zaps made at startup, and live a hum, a fan and music in bytes: eight steps a bar,
// every 1 is a bass note and every 0 a tick.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_PLASTIC, S_METAL, S_GLASS, S_BOARD, S_SNAP, S_CHEW, S_GULP, S_SPIT, S_SPLAT, S_ZAP, S_CHARGE, S_UNPLUG, S_DOWN, S_BOOT, S_THUD, S_HURT, S_TOOTH, S_BAD, S_CARD, S_HOP, S_LUNGE, S_CORE, S_WIN, S_UI, S_COUNT };
struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float gl, gr; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 991;
    volatile float humK = 0, fanK = 0, volume = 0.8f, music = 0; volatile int song = 0, tense = 0;      // set every frame
    float hk = 0, fk = 0, mk = 0, n1 = 0, n2 = 0, ph = 0; double step = 0; int stepN = 0; float bf = 55, bt = 9, bph = 0, tt = 9, lt = 9, lf = 440, lph = 0, lp = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class T> void make(int id, float secs, T f) { std::vector<float>& s = snd[id]; s.resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < s.size(); i++) { s[i] = f(i / (float)RATE); pk = tmax(pk, fabsf(s[i])); } for (size_t i = 0; i < s.size(); i++) s[i] *= tmin(1.0f, (s.size() - i) / 300.0f) / pk; }
    static float tone(float f, float t, float d) { return sinf(2 * PI * f * t) * expf(-t * d); }
    // a crunch is a handful of little breaks, each a filtered click, close together at first
    void crunch(int id, float secs, int breaks, float bright, float body, float ring, float rf) {
        std::vector<float> at, g, br; for (int i = 0; i < breaks; i++) { float u = (n() + 1) * 0.5f; at.push_back(u * u * secs * 0.75f); g.push_back(0.35f + 0.65f * fabsf(n())); br.push_back(bright * (0.6f + 0.8f * fabsf(n()))); } at[0] = 0; g[0] = 1; float a = 0, b = 0;
        make(id, secs, [&](float t) { float e = 0, c = bright, x = 0; for (int i = 0; i < breaks; i++) if (t >= at[i]) { float u = t - at[i], k = g[i] * expf(-u * 95); if (k > e) { e = k; c = br[i]; } if (ring > 0) x += ring * g[i] * tone(rf * (1 + i * 0.37f), u, 38); } a += (n() - a) * tmin(c, 0.95f); b += (a - b) * 0.05f; return (a - b) * e * 1.6f + x + tone(body, t, 26) * 0.8f; });
    }
    void synth() {
        crunch(S_PLASTIC, 0.30f, 16, 0.35f, 105, 0, 0); crunch(S_METAL, 0.42f, 9, 0.5f, 90, 0.28f, 780); crunch(S_GLASS, 0.62f, 24, 0.9f, 140, 0.16f, 2900); crunch(S_BOARD, 0.26f, 20, 0.6f, 160, 0, 0); crunch(S_CHEW, 0.15f, 6, 0.22f, 120, 0, 0); float a = 0, b = 0;
        make(S_SNAP, 0.12f, [&](float t) { return tone(1650, t, 120) + 0.7f * tone(2480, t, 150) + tone(170, t, 45) * 0.9f + n() * expf(-t * 420); });
        make(S_GULP, 0.30f, [&](float t) { float f = 170 + 260 * smooth(0.05f, 0.16f, t) - 180 * smooth(0.15f, 0.3f, t); static float p = 0; p += f / RATE; return sinf(2 * PI * p) * smooth(0, 0.03f, t) * expf(-t * 9); });
        make(S_SPIT, 0.28f, [&](float t) { a += (n() - a) * (0.7f - 1.8f * t); return a * smooth(0, 0.01f, t) * expf(-t * 15) + tone(240 - 400 * t, t, 20) * 0.5f; }); a = 0;
        make(S_SPLAT, 0.35f, [&](float t) { a += (n() - a) * 0.12f; return a * 3 * expf(-t * 18) + tone(110, t, 22) + n() * 0.15f * expf(-t * 60); });
        make(S_ZAP, 0.55f, [&](float t) { float g = fabsf(sinf(2 * PI * 50 * t)) > 0.55f ? 1.f : 0.15f; return (n() * 0.8f + (fmodf(t * 118, 1.0f) - 0.5f) * 1.6f) * g * expf(-t * 7); });
        make(S_CHARGE, 0.95f, [&](float t) { static float p = 0; p += (130 + 900 * t * t) / RATE; return (fmodf(p, 1.0f) - 0.5f) * smooth(0, 0.95f, t) * (0.6f + 0.4f * sinf(2 * PI * (10 + 24 * t) * t)); });
        make(S_UNPLUG, 0.35f, [&](float t) { return n() * expf(-t * 90) + tone(620 - 900 * t, t, 14) * 0.6f; });
        make(S_DOWN, 0.95f, [&](float t) { static float p = 0; p += (520 * expf(-t * 3.2f) + 30) / RATE; return (sinf(2 * PI * p) + 0.3f * sinf(6 * PI * p)) * (1 - t / 0.95f); });
        make(S_BOOT, 0.5f, [&](float t) { return (fmodf(t * 990, 1.0f) < 0.5f ? 0.5f : -0.5f) * (t < 0.16f ? 1.f : 0.f) + tone(3200, t > 0.2f ? t - 0.2f : 9, 90) * 0.4f; });
        a = 0; make(S_THUD, 0.5f, [&](float t) { a += (n() - a) * 0.2f; return tone(48 + 70 * expf(-t * 40), t, 10) * 1.4f + a * expf(-t * 22) * 1.8f; });
        make(S_HURT, 0.4f, [&](float t) { return tone(150 - 120 * t, t, 9) + n() * 0.5f * expf(-t * 26); }); make(S_TOOTH, 0.7f, [&](float t) { float s = 0; for (int i = 0; i < 5; i++) { float q = 0.55f * (1 - powf(0.55f, (float)i)) * 1.1f; if (t > q) s += tone(2350 + i * 90, t - q, 70) * powf(0.7f, (float)i); } return s; });
        make(S_BAD, 0.7f, [&](float t) { static float p = 0; p += (170 - 90 * t + 14 * sinf(t * 40)) / RATE; return (fmodf(p, 1.0f) - 0.5f) * expf(-t * 3) * smooth(0, 0.02f, t); }); make(S_CARD, 0.16f, [&](float t) { float f = fmodf(t * 62, 1.0f); return n() * expf(-f * 7) * expf(-t * 12); });
        make(S_HOP, 0.09f, [&](float t) { return tone(420 + 900 * t, t, 38) + n() * 0.3f * expf(-t * 160); }); a = b = 0; make(S_LUNGE, 0.32f, [&](float t) { a += (n() - a) * (0.08f + 0.5f * smooth(0, 0.1f, t) * (1 - t * 3)); return a * smooth(0, 0.06f, t) * expf(-t * 8); });
        make(S_CORE, 0.9f, [&](float t) { static const float f[3] = { 392, 587, 784 }; float s = 0; for (int i = 0; i < 3; i++) if (t > i * 0.07f) s += tone(f[i], t - i * 0.07f, 5) + 0.3f * tone(f[i] * 2.76f, t - i * 0.07f, 11); return s; });
        make(S_WIN, 1.5f, [&](float t) { static const float f[8] = { 196, 0, 294, 0, 392, 494, 0, 587 }; float s = 0; for (int i = 0; i < 8; i++) if (f[i] > 0 && t > i * 0.09f) { float u = t - i * 0.09f; s += (fmodf(u * f[i], 1.0f) < 0.4f ? 0.5f : -0.5f) * expf(-u * 5); } return s; }); make(S_UI, 0.05f, [&](float t) { return tone(980, t, 70) + 0.4f * n() * expf(-t * 300); });
    }
    void mixInto(short* o) {
        static float L[N], R[N]; static const u8 BYTES[8] = { 0x91, 0x92, 0xB1, 0x94, 0xB5, 0xD6, 0xB6, 0xDB }; static const float ROOT[4] = { 43.65f, 43.65f, 51.91f, 38.89f }, SC[6] = { 1, 1.1892f, 1.3348f, 1.4983f, 1.7818f, 2 };
        for (int i = 0; i < N; i++) {
            hk += (humK - hk) * 0.0006f; fk += (fanK - fk) * 0.0006f; mk += (music - mk) * 0.0001f; ph += 50.0f / RATE; ph -= floorf(ph); float x = n(); n1 += (x - n1) * 0.09f; n2 += (n1 - n2) * 0.01f;
            float s = (sinf(2 * PI * ph) * 0.5f + sinf(4 * PI * ph) * 0.35f + sinf(12 * PI * ph) * 0.12f) * hk + (n1 - n2) * fk;
            step += (tense ? 7.4 : 5.2) / RATE; if (step >= 1) { step -= 1; stepN++; int bar_ = stepN / 8, b = stepN % 8; u8 by = BYTES[(song + (bar_ % 4 == 3 ? 3 : 0)) & 7]; if (by >> (7 - b) & 1) { bt = 0; bf = ROOT[bar_ / 2 % 4] * (b == 7 ? 2 : 1); } else tt = 0; if (rnd01(r) < 0.16f) { lt = 0; lf = ROOT[bar_ / 2 % 4] * 8 * SC[(int)(rnd01(r) * 5.99f)]; } }
            bt += 1.0f / RATE; tt += 1.0f / RATE; lt += 1.0f / RATE; bph += bf / RATE; bph -= floorf(bph); lph += lf / RATE; lph -= floorf(lph); float saw = bph * 2 - 1, cut = 0.02f + 0.16f * expf(-bt * 9); lp += (saw * expf(-bt * 4.5f) - lp) * cut; float mus = lp * 1.5f + x * 0.10f * expf(-tt * 130) + sinf(2 * PI * lph + 1.5f * sinf(4 * PI * lph) * expf(-lt * 8)) * 0.15f * expf(-lt * 3.5f);
            L[i] = R[i] = s + mus * mk;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= v.s->size()) { done = true; break; } float f = (float)(v.pos - p), x = (*v.s)[p] * (1 - f) + (*v.s)[p + 1] * f; L[i] += x * v.gl; R[i] += x * v.gr; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) { float a = L[i] * volume, b = R[i] * volume; a = a / (1 + fabsf(a) * 0.6f); b = b / (1 + fabsf(b) * 0.6f); o[i * 2] = (short)(clampf(a, -1, 1) * 30000); o[i * 2 + 1] = (short)(clampf(b, -1, 1) * 30000); }
    }
    static DWORD WINAPI thread(LPVOID p) { Audio& a = *(Audio*)p; while (!a.quit) { WaitForSingleObject(a.ev, 50); for (int i = 0; i < BUFS && !a.quit; i++) if (a.hdr[i].dwFlags & WHDR_DONE) { a.mixInto(a.buf[i]); a.hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(a.dev, &a.hdr[i], sizeof(WAVEHDR)); } } return 0; }
    void init() {
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); memset(buf, 0, sizeof buf); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g, float rate = 1, float pan = 0) { if (!ok || g < 0.01f) return; Voice v = { &snd[id], 0, rate, g * sqrtf(0.5f - 0.5f * pan) * 1.414f, g * sqrtf(0.5f + 0.5f * pan) * 1.414f }; EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs); }
};

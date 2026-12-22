// audio.h - every sound is synthesised at startup and mixed by hand into waveOut. The music writes itself:
// each stratum has its own scale, tempo and drone, and bosses bring a bass line.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_DIG, S_BREAK, S_CLINK, S_PLACE, S_STEP, S_PICKUP, S_SWING, S_HIT, S_HURT, S_DIE, S_SHOOT, S_ZAP, S_BOOM, S_FIRE, S_ICE, S_CRAFT, S_UI, S_EAT, S_DRINK, S_SPLASH, S_ROAR, S_SEAL, S_WIN, S_DENY, S_JUMP, S_HOOK, S_SQUISH, S_GROWL, S_MACHINE, S_LIFE, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 4242;
    volatile float vol = 0.7f, music = 0.6f, wind = 0; volatile int mood = 0; volatile bool boss = false, night = false;
    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 300.0f) / pk; }
    void synth() {
        float a = 0, b = 0; const float P2 = 2 * PI;
        make(S_DIG, 0.12f, [&](float t) { float x = n(); a += (x - a) * 0.25f; return a * expf(-t * 45) + sinf(P2 * 190 * t) * expf(-t * 60) * 0.5f; });
        a = 0; make(S_BREAK, 0.28f, [&](float t) { float x = n(); a += (x - a) * 0.22f; float g = 0.6f + 0.4f * (sinf(t * 160) > 0 ? 1 : 0); return a * g * expf(-t * 16) + sinf(P2 * (130 - 160 * t) * t) * expf(-t * 22) * 0.8f; });
        make(S_CLINK, 0.3f, [&](float t) { return (sinf(P2 * 2100 * t) + 0.6f * sinf(P2 * 3170 * t) + 0.3f * sinf(P2 * 4730 * t)) * expf(-t * 22) + n() * expf(-t * 90) * 0.5f; });
        a = 0; make(S_PLACE, 0.14f, [&](float t) { a += (n() - a) * 0.15f; return a * expf(-t * 40) + sinf(P2 * 240 * t * (1 - t)) * expf(-t * 35) * 0.9f; });
        a = 0; make(S_STEP, 0.1f, [&](float t) { a += (n() - a) * 0.12f; return a * expf(-t * 50) + sinf(P2 * 85 * t) * expf(-t * 60) * 0.3f; });
        make(S_PICKUP, 0.1f, [&](float t) { return sinf(P2 * (520 + 3800 * t) * t) * expf(-t * 30); });
        a = 0; make(S_SWING, 0.18f, [&](float t) { a += (n() - a) * (0.05f + t * 1.4f); return a * sinf(PI * t / 0.18f); });
        a = 0; make(S_HIT, 0.2f, [&](float t) { a += (n() - a) * 0.35f; return a * expf(-t * 30) + sinf(P2 * (260 - 500 * t) * t) * expf(-t * 25); });
        a = 0; make(S_HURT, 0.32f, [&](float t) { a += (n() - a) * 0.12f; return sinf(P2 * (210 - 170 * t) * t + sinf(t * 90)) * expf(-t * 9) + a * expf(-t * 14); });
        a = 0; make(S_DIE, 0.7f, [&](float t) { a += (n() - a) * 0.1f; return a * expf(-t * 6) * 1.4f + sinf(P2 * (180 - 110 * t) * t) * expf(-t * 6) * 0.8f; });
        a = 0; make(S_SHOOT, 0.2f, [&](float t) { a += (n() - a) * 0.5f; return a * expf(-t * 35) * 0.6f + sinf(P2 * (420 - 900 * t) * t) * expf(-t * 22); });
        make(S_ZAP, 0.18f, [&](float t) { float p = fmodf((1300 - 4200 * t) * t, 1); return (p < 0.5f ? 1.f : -1.f) * expf(-t * 22) * 0.6f + sinf(P2 * 1800 * t) * expf(-t * 40); });
        a = b = 0; make(S_BOOM, 1.4f, [&](float t) { float x = n(); a += (x - a) * 0.08f * (1.1f - t * 0.6f); b += (x - b) * 0.4f; return a * expf(-t * 3.2f) * 3 + b * expf(-t * 25) + sinf(P2 * (70 - 28 * t) * t) * expf(-t * 4) * 1.5f; });
        a = b = 0; make(S_FIRE, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.2f; b = b * 0.99f + (rnd01(r) < 0.004f ? 1 : 0); return a * sinf(PI * t / 0.5f) * (0.7f + b); });
        make(S_ICE, 0.35f, [&](float t) { return (sinf(P2 * 2600 * t + sinf(t * 300)) + sinf(P2 * 3900 * t) * 0.5f) * expf(-t * 14) + n() * expf(-t * 50) * 0.5f; });
        make(S_CRAFT, 0.45f, [&](float t) { float u = fmodf(t, 0.15f); return (sinf(P2 * 1150 * u) + 0.5f * sinf(P2 * 1730 * u)) * expf(-u * 30) * (t < 0.3f ? 1 : 0.8f) + n() * expf(-u * 90) * 0.4f; });
        make(S_UI, 0.05f, [&](float t) { return sinf(P2 * 640 * t) * expf(-t * 70); });
        a = 0; make(S_EAT, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return (x - a) * (fmodf(t, 0.15f) < 0.05f ? 1.f : 0.12f); });
        make(S_DRINK, 0.5f, [&](float t) { float u = fmodf(t, 0.16f); return sinf(P2 * (260 + 1500 * u) * u) * expf(-u * 14); });
        a = b = 0; make(S_SPLASH, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.4f; b += (x - b) * 0.06f; return (x - a) * expf(-t * 9) * 0.6f + b * expf(-t * 6) * 2; });
        a = b = 0; make(S_ROAR, 1.8f, [&](float t) { float x = n(); a += (x - a) * 0.09f; float f = 62 + 26 * sinf(t * 4) - t * 12; float p = fmodf(f * t, 1) * 2 - 1; b += (p + a * 2 - b) * 0.16f; return b * sinf(PI * tmin(1.0f, t / 1.8f)) * (1 + 0.6f * sinf(P2 * 23 * t)); });
        a = 0; make(S_SEAL, 3.0f, [&](float t) { a += (n() - a) * 0.03f; float s = 0, f[4] = { 98, 147, 196, 294 }; for (float q : f) s += sinf(P2 * q * t + sinf(t * 5)) * tmin(1.0f, t * 6); return s * expf(-t * 1.2f) + a * 6 * expf(-t * 1.6f); });
        make(S_WIN, 3.5f, [&](float t) { float s = 0, f[6] = { 262, 330, 392, 523, 659, 784 }; for (int i = 0; i < 6; i++) { float u = t - i * 0.14f; if (u > 0) s += sinf(P2 * f[i] * u) * expf(-u * 1.6f); } return s; });
        make(S_DENY, 0.16f, [&](float t) { return (fmodf(140 * t, 1) < 0.5f ? 1.f : -1.f) * expf(-t * 16); });
        make(S_JUMP, 0.12f, [&](float t) { return sinf(P2 * (170 + 700 * t) * t) * expf(-t * 25); });
        make(S_HOOK, 0.25f, [&](float t) { return sinf(P2 * (900 - 2200 * t) * t) * expf(-t * 12) * (sinf(t * 400) > 0 ? 1.f : 0.5f); });
        a = 0; make(S_SQUISH, 0.25f, [&](float t) { a += (n() - a) * (0.06f + 0.05f * sinf(t * 80)); return a * expf(-t * 14) * 2 + sinf(P2 * (150 + 200 * t) * t) * expf(-t * 18) * 0.5f; });
        a = b = 0; make(S_GROWL, 0.7f, [&](float t) { a += (n() - a) * 0.1f; float p = fmodf((88 + 20 * sinf(t * 9)) * t, 1) * 2 - 1; b += (p + a - b) * 0.14f; return b * sinf(PI * t / 0.7f); });
        a = 0; make(S_MACHINE, 0.4f, [&](float t) { a += (n() - a) * 0.08f; return (a + 0.4f * sinf(P2 * 55 * t)) * (0.6f + 0.4f * sinf(P2 * 20 * t)) * sinf(PI * t / 0.4f); });
        make(S_LIFE, 1.6f, [&](float t) { return (sinf(P2 * 440 * t) + 0.7f * sinf(P2 * 554 * t) + 0.6f * sinf(P2 * 880 * t + sinf(t * 20))) * expf(-t * 2.4f) * tmin(1.0f, t * 20); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    // ---- the tune
    struct Note { float f, ph, env, dec, pan; int w; }; Note nt[12] = {}; int nn = 0, step = 0; float stepT = 0, dr1 = 0, dr2 = 0, nz = 0, nz2 = 0, bs = 0; std::vector<float> dly = std::vector<float>(44100 * 2, 0.0f); int dp = 0; int lastDeg = 3;
    void note(float f, float env, float dec, float pan, int w) { Note& k = nt[nn++ % 12]; k.f = f; k.ph = 0; k.env = env; k.dec = dec; k.pan = pan; k.w = w; }
    void mixInto(short* o) {
        static float m[N * 2]; static const float SC[8][7] = { { 0,2,4,7,9,12,14 }, { 0,2,3,7,8,12,14 }, { 0,2,7,9,11,14,16 }, { 0,1,5,7,8,12,13 }, { 0,4,6,7,11,14,18 }, { 0,1,4,5,8,12,13 }, { 0,3,5,6,10,12,15 }, { 0,1,3,6,7,12,13 } };
        static const float ROOT[8] = { 196, 174.6f, 220, 146.8f, 185, 130.8f, 116.5f, 98 }, TEMPO[8] = { 0.36f, 0.44f, 0.5f, 0.42f, 0.33f, 0.38f, 0.27f, 0.46f }; int md = mood; float mu = music * 0.55f;
        for (int i = 0; i < N; i++) {
            stepT -= 1.0f / RATE; if (stepT <= 0) { step++; float T = TEMPO[md]; if (boss) T = 0.155f; stepT += T; float root = ROOT[md];
                if (boss) { static const int bl[16] = { 0,0,12,0,3,0,1,0, 0,0,12,0,6,5,3,1 }; note(root * 0.25f * powf(2, bl[step & 15] / 12.0f), 0.5f, 9, 0, 1); if (step % 4 == 2 || rnd01(r) < 0.18f) { lastDeg = clampi(lastDeg + (int)(rnd32(r) % 5) - 2, 0, 6); note(root * powf(2, SC[md][lastDeg] / 12), 0.2f, 6, n() * 0.6f, 2); } }
                else { bool rest = (step / 32) % 3 == 2; if (!rest && rnd01(r) < (step % 4 == 0 ? 0.75f : 0.36f)) { lastDeg = clampi(lastDeg + (int)(rnd32(r) % 5) - 2, 0, 6); note(root * (rnd01(r) < 0.25f ? 2 : 1) * powf(2, SC[md][lastDeg] / 12), 0.20f, 2.6f, n() * 0.7f, md & 1); } if (step % 16 == 0) note(root * 0.5f * ((step / 16) & 1 ? powf(2, SC[md][3] / 12) : 1), 0.24f, 0.7f, 0, 0); } }
            float L = 0, R = 0; for (auto& k : nt) if (k.env > 0.0005f) { k.ph += k.f / RATE; if (k.ph > 1) k.ph -= 1; k.env *= 1 - k.dec / RATE; float s = k.w == 0 ? sinf(k.ph * 2 * PI) + 0.25f * sinf(k.ph * 4 * PI) : k.w == 1 ? (k.ph < 0.5f ? k.ph * 4 - 1 : 3 - k.ph * 4) : (k.ph < 0.25f ? 0.7f : -0.3f); s *= k.env; L += s * (1 - k.pan * 0.5f); R += s * (1 + k.pan * 0.5f); }
            float d = dly[dp]; dly[dp] = (L + R) * 0.35f + d * 0.48f; dp = (dp + 1) % (int)(RATE * 0.41f); L += d * 0.6f; R += dly[(dp + 5000) % (int)(RATE * 0.41f)] * 0.6f;
            dr1 += ROOT[md] * 0.25f / RATE; if (dr1 > 1) dr1 -= 1; dr2 += ROOT[md] * 0.3757f / RATE; if (dr2 > 1) dr2 -= 1; bs += 0.13f / RATE; if (bs > 1) bs -= 1; float dd = (sinf(dr1 * 2 * PI) + 0.6f * sinf(dr2 * 2 * PI)) * 0.035f * (0.7f + 0.3f * sinf(bs * 2 * PI));
            float x = n(); nz += (x - nz) * 0.01f; nz2 += (nz - nz2) * 0.05f; float amb = nz * (0.10f + wind * 0.5f * (0.6f + 0.4f * sinf(bs * 6 * PI))); m[i * 2] = (L + dd) * mu + amb; m[i * 2 + 1] = (R + dd) * mu + amb;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float f = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * f; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs); for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.6f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float rate) { if (!ok) return; Voice v = { &snd[id], 0, rate, l, rr }; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) { float d = len(rel), g = gain * 6.0f / (6.0f + d * d * 0.12f); if (g < 0.01f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.7f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.2f, g * sqrtf(0.5f * (1 + pan)) * 1.2f, rate * (0.93f + rnd() * 0.14f)); }
};

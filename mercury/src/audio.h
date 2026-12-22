// audio.h - every sound is synthesised: effects at startup, music and the rolling mercury live in the mixer thread (waveOut).
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
#undef S_OK   // windows.h has its own

enum Snd { S_MOVE, S_OK, S_BACK, S_SPLIT, S_JOIN, S_MIX, S_DYE, S_WASH, S_FREEZE, S_THAW, S_DOOR, S_PAD, S_GOAL, S_WIN, S_FAIL, S_DROP, S_TROPHY, S_START, S_TICK, S_WARP, S_CRUMBLE, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 4242;
    volatile float volSfx = 0.8f, volMus = 0.6f, roll = 0, ice = 0, bright = 0.5f; volatile int world = 0;
    float rl = 0, il = 0, br = 0.5f, mv = 0, n1 = 0, n2 = 0, n3 = 0, n4 = 0; double beat = 0; double ph[12] = {}; float pf[4] = { 110, 165, 220, 277 }; struct Pluck { double p; float f, a, pan; } pl[10] = {}; int plN = 0, lastStep = -1; std::vector<float> dl, dr2; size_t dp = 0; float lpL = 0, lpR = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 24.0f) / pk; }
    void echo(int id, float d, float g, int k) { auto s = snd[id]; size_t o = (size_t)(d * RATE); snd[id].resize(s.size() + o * k, 0); float a = 1; for (int j = 1; j <= k; j++) { a *= g; for (size_t i = 0; i < s.size(); i++) snd[id][i + o * j] += s[i] * a; } }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0; auto bell = [&](float t, float f, float d) { return t < 0 ? 0.0f : (sinf(T * f * t) + 0.45f * sinf(T * f * 2.76f * t) * expf(-t * 9) + 0.25f * sinf(T * f * 5.4f * t) * expf(-t * 18)) * expf(-t * d) * tmin(1.0f, t * 300); };
        auto blip = [&](float t, float f0, float f1, float d, float len2) { float f = f1 + (f0 - f1) * expf(-t * 1 / len2); (void)f; return sinf(T * (f1 * t + (f0 - f1) * len2 * (1 - expf(-t / len2)))) * expf(-t * d); };
        make(S_MOVE, 0.09f, [&](float t) { return sinf(T * 1180 * t) * expf(-t * 55) + sinf(T * 2360 * t) * expf(-t * 90) * 0.3f; });
        make(S_OK, 0.5f, [&](float t) { return bell(t, 880, 9) + bell(t - 0.055f, 1318.5f, 8); }); make(S_BACK, 0.35f, [&](float t) { return bell(t, 880, 13) + bell(t - 0.05f, 587.3f, 11); });
        make(S_SPLIT, 0.4f, [&](float t) { return blip(t, 260, 900, 14, 0.05f) + (t > 0.07f ? blip(t - 0.07f, 340, 1250, 17, 0.04f) * 0.8f : 0); }); make(S_JOIN, 0.45f, [&](float t) { return blip(t, 950, 210, 10, 0.05f) + 0.3f * blip(t, 1900, 420, 16, 0.05f); });
        make(S_MIX, 1.2f, [&](float t) { return blip(t, 800, 220, 8, 0.05f) + 0.6f * bell(t - 0.06f, 659, 4) + 0.6f * bell(t - 0.13f, 987.8f, 4) + 0.5f * bell(t - 0.20f, 1318.5f, 4); });
        a = b = 0; make(S_DYE, 0.8f, [&](float t) { float x = n(); a += (x - a) * (0.05f + 0.25f * expf(-t * 7)); return a * expf(-t * 7) * 1.4f + blip(t, 300, 620, 6, 0.12f) * 0.5f + 0.35f * sinf(T * (500 + 300 * t) * t + 3 * sinf(T * 23 * t)) * expf(-t * 7); });
        a = 0; make(S_WASH, 1.0f, [&](float t) { float x = n(); a += (x - a) * 0.4f; return (x - a) * sinf(PI * t) * 0.7f + a * sinf(PI * t) * (0.5f + 0.5f * sinf(t * 70)) * 0.7f; });
        a = 0; u32 cr = 77; float hit = 0; make(S_FREEZE, 1.3f, [&](float t) { if (rnd01(cr) < 0.0025f * expf(-t * 2.5f) + 0.0002f) hit = 1; hit *= 0.985f; float x = n(); a += (x - a) * 0.5f; return (x - a) * hit * 0.9f + 0.35f * bell(t, 2093, 5) + 0.3f * bell(t - 0.05f, 2637, 5) + 0.25f * bell(t - 0.11f, 3136, 5) + (x - a) * 0.10f * expf(-t * 3); });
        a = 0; make(S_THAW, 1.1f, [&](float t) { float x = n(); a += (x - a) * 0.12f; return (x - a) * 0.4f * expf(-t * 4) + a * expf(-t * 3) + blip(t, 180, 420, 5, 0.3f) * 0.5f; });
        a = 0; make(S_DOOR, 0.6f, [&](float t) { a += (n() - a) * 0.08f; return a * sinf(PI * tmin(1.0f, t / 0.6f)) * 1.2f + sinf(T * (90 + 70 * t) * t) * 0.5f * expf(-t * 3) + (t > 0.44f ? sinf(T * 130 * t) * expf(-(t - 0.44f) * 40) : 0); });
        make(S_PAD, 0.3f, [&](float t) { return sinf(T * 220 * t) * expf(-t * 25) + bell(t - 0.03f, 660, 15) * 0.5f; });
        make(S_GOAL, 1.8f, [&](float t) { return bell(t, 523.25f, 3) + bell(t - 0.08f, 659.25f, 3) + bell(t - 0.16f, 783.99f, 3) + 0.8f * bell(t - 0.24f, 1046.5f, 2.6f); });
        make(S_WIN, 3.2f, [&](float t) { float s = 0; static const float f[6] = { 261.6f, 392, 523.25f, 659.25f, 987.77f, 1318.5f }; for (int i = 0; i < 6; i++) s += bell(t - 0.09f * i, f[i], 1.5f); return s; }); echo(S_WIN, 0.27f, 0.3f, 3);
        make(S_FAIL, 1.6f, [&](float t) { return bell(t, 311.1f, 3) + bell(t - 0.16f, 233.1f, 3) + 0.8f * bell(t - 0.34f, 155.6f, 2.5f); });
        make(S_DROP, 0.5f, [&](float t) { return blip(t, 1400, 260, 11, 0.12f); }); make(S_TROPHY, 1.6f, [&](float t) { return bell(t, 1174.7f, 3.5f) + bell(t - 0.10f, 1568, 3) + 0.6f * bell(t - 0.10f, 2349, 4); }); echo(S_TROPHY, 0.21f, 0.25f, 2);
        a = 0; make(S_START, 1.4f, [&](float t) { a += (n() - a) * (0.01f + 0.12f * t); return a * sinf(PI * t / 1.4f) * 1.2f + 0.35f * bell(t - 0.5f, 523.25f, 4) + 0.35f * bell(t - 0.5f, 783.99f, 4); }); make(S_TICK, 0.05f, [&](float t) { return sinf(T * 1760 * t) * expf(-t * 90); });
        make(S_WARP, 0.9f, [&](float t) { return blip(t, 180, 1500, 6, 0.16f) * 0.8f + 0.5f * sinf(T * 330 * t + 5 * sinf(T * 7 * t)) * sinf(PI * t / 0.9f) + 0.5f * bell(t - 0.16f, 1174.7f, 5); }); echo(S_WARP, 0.13f, 0.35f, 3);
        a = 0; hit = 0; make(S_CRUMBLE, 0.7f, [&](float t) { if (rnd01(cr) < 0.004f * expf(-t * 4)) hit = 1; hit *= 0.990f; float x = n(); a += (x - a) * 0.22f; return a * (hit + 0.5f * expf(-t * 12)) + sinf(T * (110 - 50 * t) * t) * expf(-t * 9) * 0.5f; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI;
        // four chords per world, as semitones over A2; pads drift between them while a sparse glassy line picks notes out
        static const int CH[8][4][4] = { { {0,7,12,16},{-4,8,12,15},{-7,5,12,17},{-2,7,10,14} }, { {0,7,10,15},{3,10,14,19},{-4,7,12,15},{-2,5,10,14} }, { {0,7,14,19},{-5,7,11,14},{-3,9,12,16},{2,9,14,17} }, { {-3,4,9,12},{-7,5,9,16},{0,7,12,16},{-5,2,11,14} },
            { {-2,5,8,15},{-4,8,12,15},{1,5,8,17},{-5,3,10,13} }, { {0,4,11,18},{2,9,13,18},{-3,4,11,16},{-1,6,11,14} }, { {-5,2,7,14},{0,3,10,14},{-2,5,10,12},{-7,5,8,12} }, { {0,7,10,17},{0,5,10,15},{-2,5,8,15},{-4,3,10,15} } };
        const float bpm[8] = { 84, 92, 72, 96, 88, 76, 80, 104 }; int w = world & 7; mv += (volMus - mv) * 0.05f; rl += (roll - rl) * 0.12f; il += (ice - il) * 0.1f; br += (bright - br) * 0.01f;
        for (int i = 0; i < N; i++) {
            beat += bpm[w] / 60.0 / RATE; int step = (int)(beat * 4), bar4 = (int)(beat / 8) & 3; const int* c = CH[w][bar4]; float L = 0, R = 0;
            for (int k = 0; k < 4; k++) { float f = 110 * powf(2, c[k] / 12.0f); if (i == 0) pf[k] += (f - pf[k]) * 0.06f; for (int d = 0; d < 2; d++) { double& p = ph[k * 2 + d]; p += pf[k] * (d ? 1.003f : 0.998f) / RATE; if (p > 1) p -= 1; float x = (float)p, s = sinf(T * x) + 0.35f * sinf(T * 2 * x) + 0.12f * sinf(T * 3 * x); (d ? L : R) += s * 0.045f; } }
            if (step != lastStep) { lastStep = step; static const int PAT[8][16] = { {1,0,0,1,0,0,1,0,0,0,1,0,0,1,0,0}, {1,0,1,0,0,1,0,1,0,0,1,0,1,0,0,1}, {1,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0}, {1,1,0,1,0,1,1,0,1,0,0,1,0,1,1,0}, {1,0,0,1,1,0,0,1,0,0,1,1,0,0,1,0}, {1,0,0,0,1,0,0,1,0,0,0,1,0,0,1,0}, {1,0,1,1,0,0,0,0,1,0,1,0,0,0,0,1}, {1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,0} }; if (PAT[w][step & 15] && rnd01(r) < 0.55f + 0.4f * br) { Pluck& q = pl[plN++ % 10]; int k = (int)(rnd01(r) * 4); q.f = 440 * powf(2, (c[k] + (rnd01(r) < 0.3f ? 12 : 0)) / 12.0f); q.p = 0; q.a = 0.07f + 0.05f * rnd01(r); q.pan = rnd01(r); } }
            for (Pluck& q : pl) if (q.a > 0.0004f) { q.p += 1.0 / RATE; float t = (float)q.p, s = sinf(T * fmodf(q.f * t, 1.0f) + 1.6f * expf(-t * 7) * sinf(T * fmodf(q.f * 2 * t, 1.0f))) * expf(-t * 3.2f) * q.a; L += s * (1 - q.pan * 0.8f); R += s * (0.2f + q.pan * 0.8f); if (t > 2.5f) q.a = 0; }
            { float kick = (float)(beat - floor(beat)) * 60 / bpm[w]; if (w != 2 && w != 5) { float s = sinf(T * (44 * kick + 5 * (1 - expf(-kick * 28)))) * expf(-kick * 9) * 0.13f * br; L += s; R += s; } }
            float eL = dl[dp], eR = dr2[dp]; dl[dp] = R * 0.6f + eR * 0.45f; dr2[dp] = L * 0.6f + eL * 0.45f; dp = (dp + 1) % dl.size(); lpL += (L + eL * 0.6f - lpL) * (0.12f + 0.3f * br); lpR += (R + eR * 0.6f - lpR) * (0.12f + 0.3f * br);
            // the mercury: heavy liquid rumble that brightens with speed; frozen, it scrapes
            float x = n(); n1 += (x - n1) * (0.010f + 0.05f * rl); n2 += (n1 - n2) * (0.010f + 0.05f * rl); n3 += (x - n3) * 0.35f; n4 += (n3 - n4) * 0.12f; float wob = 0.75f + 0.25f * sinf((float)fmod(beat * 9, 6.2831853)); float liq = (n1 - n2 * 0.3f) * rl * 2.0f * wob * (1 - il), scr = (n3 - n4) * rl * 0.35f * il; float s = (liq + scr) * volSfx * 0.8f;
            m[i * 2] = lpL * mv * 1.5f + s; m[i * 2 + 1] = lpR * mv * 1.5f + s;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * volSfx; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * 0.4f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); dl.assign((size_t)(RATE * 0.41f), 0); dr2.assign(dl.size(), 0); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = 0.5f, float pan = 0, float rate = 1) { if (!ok) return; pan = clampf(pan, -0.8f, 0.8f); Voice v = { &snd[id], 0, rate, gain * (1 - tmax(0.0f, pan)), gain * (1 + tmin(0.0f, pan)) }; EnterCriticalSection(&cs); if (voices.size() < 32) voices.push_back(v); LeaveCriticalSection(&cs); }
};

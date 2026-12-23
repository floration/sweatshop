// audio.h - every sound is synthesized: short ones at startup, the forest, breath and falling trees live in the mixer (waveOut).
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CHOP, S_CHOP2, S_CHOPBIG, S_CHIP, S_STUCK, S_FREE, S_GLANCE, S_SNAP, S_SNAP2, S_CRACK, S_STEP, S_STEP2, S_BOOM, S_BRUSH, S_HONE, S_CHIPFALL, S_BIRD, S_BIRD2, S_BIRD3, S_TICK, S_GOOD, S_CASH, S_WEDGE, S_POUR, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 4242;
    volatile float sawV = 0, sawBig = 0, sawBite = 0, eng = 0, engOn = 0, engLoad = 0;   // blade speed 0..1, bow saw or tree saw, teeth in wood; engine speed, running, working
    float sv = 0, sb = 0, s1 = 0, s2 = 0, s3 = 0, eg = 0, eo = 0, el = 0, e1 = 0, e2 = 0, e3 = 0; double ep = 0, cp = 0, tp = 0;
    volatile float vol = 0.8f, wind = 0.3f, whoosh = 0, groan = 0, rush = 0, breath = 0, groanPitch = 1;
    float w1 = 0, w2 = 0, w3 = 0, ws = 0, wl = 0, gs = 0, gp = 0, gv = 0, rs = 0, r1 = 0, r2 = 0, bs = 0, b1 = 0, b2 = 0; double bph = 0, t = 0; float birdIn = 2; std::vector<float> dl, dr; size_t dp = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 900.0f) / pk; }
    // a trunk rings like a free bar: modes, each dying away faster than the one below, plus the crunch of the edge going in
    template<class F> void wood(int id, float secs, float f0, float dec, float crunch, F extra) { float a = 0, b = 0; float ph[6]; for (float& p : ph) p = rnd01(r) * 6.28f; make(id, secs, [&](float t) { static const float q[6] = { 1, 1.71f, 2.76f, 4.1f, 5.4f, 7.3f }, g[6] = { 1, 0.7f, 0.55f, 0.35f, 0.25f, 0.16f }; float s = 0; for (int i = 0; i < 6; i++) s += g[i] * sinf(6.2832f * f0 * q[i] * t + ph[i]) * expf(-t * dec * (1 + i * 0.75f)); float x = n(); a += (x - a) * 0.35f; b += (a - b) * 0.08f; return s * tmin(1.0f, t * 1500) + (a - b) * crunch * expf(-t * 90) * 2 + extra(t); }); }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0, hit = 0; auto none = [](float) { return 0.0f; };
        wood(S_CHOP, 0.42f, 205, 30, 1.0f, none); wood(S_CHOP2, 0.42f, 236, 34, 1.2f, none); wood(S_CHOPBIG, 0.9f, 74, 11, 1.2f, [&](float t) { return 0.6f * sinf(T * 47 * t) * expf(-t * 9); });
        a = b = 0; make(S_CHIP, 0.30f, [&](float t) { if (rnd01(r) < 0.012f * expf(-t * 14)) hit = 1; hit *= 0.975f; float x = n(); a += (x - a) * 0.5f; return (x - a) * hit + 0.4f * sinf(T * 620 * t) * expf(-t * 60); });
        wood(S_STUCK, 0.32f, 150, 46, 0.5f, none); a = 0; make(S_FREE, 0.35f, [&](float t) { float f = 380 + 260 * t; float x = n(); a += (x - a) * 0.3f; return (fmodf(f * t, 1.0f) * 2 - 1) * (0.5f + 0.5f * sinf(T * 31 * t)) * expf(-t * 11) * 0.6f + a * expf(-t * 30); });
        make(S_GLANCE, 0.6f, [&](float t) { return (sinf(T * 2380 * t) + 0.6f * sinf(T * 3910 * t) + 0.4f * sinf(T * 6230 * t)) * expf(-t * 14) * 0.6f + n() * expf(-t * 160); });
        for (int k = 0; k < 2; k++) { hit = 0; a = 0; make(k ? S_SNAP2 : S_SNAP, 0.25f, [&](float t) { float x = n(); a += (x - a) * (k ? 0.6f : 0.4f); return a * expf(-t * (k ? 110 : 70)) + 0.5f * sinf(T * (k ? 1150 : 760) * t) * expf(-t * 60) + 0.35f * sinf(T * (k ? 420 : 280) * t) * expf(-t * 38); }); }
        a = b = 0; hit = 0; make(S_CRACK, 1.5f, [&](float t) { if (rnd01(r) < 0.010f * expf(-t * 2.6f)) hit = 0.5f + rnd01(r); hit *= 0.986f; float x = n(); a += (x - a) * 0.45f; b += (x - b) * 0.05f; return a * hit + (x - a) * expf(-t * 45) + 0.8f * sinf(T * (105 - 30 * t) * t) * expf(-t * 8) + b * expf(-t * 4); });
        for (int k = 0; k < 2; k++) { a = b = 0; make(k ? S_STEP2 : S_STEP, 0.22f, [&](float t) { float x = n(); a += (x - a) * (k ? 0.16f : 0.12f); b += (x - b) * 0.5f; float e = expf(-powf((t - 0.03f) * 38, 2)) + 0.6f * expf(-powf((t - 0.11f) * 30, 2)); return a * e + (b - a) * 0.22f * e; }); }
        a = b = 0; make(S_BOOM, 3.6f, [&](float t) { float x = n(); a += (x - a) * (0.010f + 0.10f * expf(-t * 7)); b += (a - b) * 0.05f; return a * 2.4f * expf(-t * 1.9f) + 1.1f * sinf(T * (28 * t + 26 * 0.08f * (1 - expf(-t / 0.08f)))) * expf(-t * 2.8f); });
        a = b = 0; hit = 0; make(S_BRUSH, 2.2f, [&](float t) { if (rnd01(r) < 0.004f * expf(-t * 1.5f)) hit = 1; hit *= 0.98f; float x = n(); a += (x - a) * 0.55f; b += (x - b) * 0.12f; float e = tmin(1.0f, t * 9) * expf(-t * 2.2f); return (a - b) * e + a * hit * 0.9f * e; });
        a = 0; make(S_HONE, 0.34f, [&](float t) { float x = n(); a += (x - a) * 0.4f; float e = sinf(PI * tmin(1.0f, t / 0.34f)); return ((x - a) * 0.8f + 0.25f * sinf(T * (3100 + 900 * t) * t)) * e; });
        make(S_CHIPFALL, 0.12f, [&](float t) { return sinf(T * 910 * t) * expf(-t * 70) + 0.5f * sinf(T * 1640 * t) * expf(-t * 95) + n() * 0.3f * expf(-t * 140); });
        make(S_BIRD, 1.5f, [&](float t) { float s = 0; static const float f[5] = { 3900, 3400, 3900, 3100, 2850 }; for (int i = 0; i < 5; i++) { float q = t - i * 0.23f; if (q > 0 && q < 0.19f) s += sinf(T * (f[i] * q + 240 * q * q * 3)) * sinf(PI * q / 0.19f); } return s; });
        make(S_BIRD2, 1.1f, [&](float t) { float s = 0; for (int i = 0; i < 9; i++) { float q = t - i * 0.105f; if (q > 0 && q < 0.07f) s += sinf(T * (4700 * q - 9000 * q * q)) * sinf(PI * q / 0.07f) * (0.5f + 0.06f * i); } return s; });
        make(S_BIRD3, 1.6f, [&](float t) { float s = 0; for (int i = 0; i < 2; i++) { float q = t - i * 0.62f; if (q > 0 && q < 0.5f) s += (sinf(T * 1180 * (i ? 0.84f : 1) * q + 1.2f * sinf(T * 27 * q)) + 0.2f * sinf(T * 2360 * q)) * sinf(PI * q / 0.5f); } return s; });
        make(S_TICK, 0.07f, [&](float t) { return sinf(T * 520 * t) * expf(-t * 80) + sinf(T * 1310 * t) * expf(-t * 120) * 0.5f; });
        make(S_CASH, 0.55f, [&](float t) { float s = 0; static const float at[4] = { 0, 0.055f, 0.10f, 0.17f }, f[4] = { 2650, 3340, 2980, 3960 }; for (int i = 0; i < 4; i++) { float q = t - at[i]; if (q > 0) s += (sinf(T * f[i] * q) + 0.55f * sinf(T * f[i] * 1.52f * q) + 0.3f * sinf(T * f[i] * 2.37f * q)) * expf(-q * (17 - i * 2.5f)); } return s; });   // coins in a palm
        make(S_WEDGE, 0.4f, [&](float t) { return (sinf(T * 1240 * t) + 0.6f * sinf(T * 1985 * t) + 0.3f * sinf(T * 3320 * t)) * expf(-t * 26) * 0.6f + sinf(T * 170 * t) * expf(-t * 30) + n() * 0.5f * expf(-t * 190); });
        a = b = 0; make(S_POUR, 2.2f, [&](float t) { float x = n(); a += (x - a) * 0.25f; b += (a - b) * 0.06f; float g = 0.5f + 0.5f * sinf(T * (7 + 2 * t) * t); return ((a - b) * 0.5f + sinf(T * (240 + 260 * t + 60 * g) * t) * 0.5f * g) * tmin(1.0f, t * 6) * tmin(1.0f, (2.2f - t) * 4); });
        // the one bit of music: a few plucked notes when a tree is down
        make(S_GOOD, 4.2f, [&](float t) { float s = 0; static const float f[5] = { 146.8f, 220, 293.7f, 370, 440 }; for (int i = 0; i < 5; i++) { float q = t - i * 0.16f; if (q > 0) for (int h = 1; h < 7; h++) s += sinf(T * f[i] * h * q) * expf(-q * (1.1f + h * 0.9f)) / (h * h * 0.6f + 0.4f) * tmin(1.0f, q * 400); } return s; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mix(short* o) {
        static float m[N * 2]; birdIn -= N / (float)RATE; if (birdIn < 0) { birdIn = 2.5f + 9 * rnd01(r); if (rush < 0.1f) play(S_BIRD + (int)(rnd01(r) * 3), 0.035f + 0.05f * rnd01(r), rnd01(r) * 1.6f - 0.8f, 0.85f + 0.35f * rnd01(r)); }
        for (int i = 0; i < N; i++) {
            t += 1.0 / RATE; float x = n(), y = n(); ws += (whoosh - ws) * 0.004f; gs += (groan - gs) * 0.0006f; rs += (rush - rs) * 0.0004f; bs += (breath - bs) * 0.0002f;
            // wind in the crowns, slow gusts
            float gust = 0.6f + 0.4f * sinf((float)t * 0.37f) * sinf((float)t * 0.23f + 1); w1 += (x - w1) * 0.05f; w2 += (w1 - w2) * 0.04f; w3 += (y - w3) * 0.30f; float amb = (w1 - w2) * 0.16f * wind * gust, hiss = (y - w3) * 0.010f * wind * gust;
            // the axe through the air
            wl += (x - wl) * (0.02f + 0.16f * ws); float wh = wl * ws * ws * 0.55f;
            // fibers under load: a slow stick and slip
            gp += (26 + 38 * gs) * groanPitch * (1 + 0.3f * sinf((float)t * 3.1f)) / RATE; if (gp > 1) { gp -= 1; gv = 0.7f + 0.6f * rnd01(r); } float gr = gv * expf(-gp * 9) * sinf(6.2832f * gp * 7.3f) * gs * 0.42f;
            // a crown coming down through the air
            r1 += (x - r1) * (0.03f + 0.22f * rs); r2 += (r1 - r2) * 0.02f; float ru = (r1 - r2) * rs * 0.95f;
            // breath
            bph += (0.35 + 0.55 * bs) / RATE; if (bph > 1) bph -= 1; float bp = (float)bph, be = bp < 0.38f ? sinf(PI * bp / 0.38f) * 0.6f : bp < 0.88f ? sinf(PI * (bp - 0.38f) / 0.5f) : 0; b1 += (y - b1) * (bp < 0.38f ? 0.30f : 0.16f); b2 += (b1 - b2) * 0.05f; float br = (b1 - b2) * be * bs * bs * 0.22f;
            // a hand saw: teeth ticking through fibers, and the long blade singing a little
            sv += (sawV - sv) * 0.003f; sb += (sawBite - sb) * 0.002f; tp += (90 + (sawBig > 0.5f ? 50 : 130) * sv) * sv / RATE * 1.6; if (tp > 1) tp -= 1; float tk = expf(-(float)tp * 5); s1 += (x - s1) * (sawBig > 0.5f ? 0.22f + 0.10f * sv : 0.42f + 0.15f * sv); s2 += (s1 - s2) * (sawBig > 0.5f ? 0.045f : 0.10f); float sw = (s1 - s2) * (0.45f + 0.75f * tk) * sv * (0.10f + 0.55f * sb) * 0.60f; if (sawBig > 0.5f) sw += sinf((float)(t * 6.2832 * 412)) * sinf((float)(t * 6.2832 * 1.9)) * sv * sv * 0.012f;
            // a two-stroke: one bang a turn through a small muffler, the chain hissing over it, wood adding grit
            float en = 0; eo += (engOn - eo) * 0.0004f; if (eo > 0.002f) { eg += (eng - eg) * 0.0012f; el += (engLoad - el) * 0.001f; ep += (46 + 158 * eg) * (1 + 0.025f * y * (1 - eg)) / RATE; if (ep > 1) ep -= 1; float q = (float)ep, bang = expf(-q * 7) * sinf(6.2832f * q * 3.1f) + 0.55f * expf(-q * 4) * sinf(6.2832f * q * 6.7f + 1) + 0.30f * expf(-q * 16) * x; e1 += (bang - e1) * (0.16f + 0.30f * eg); e2 += (x - e2) * 0.50f; e3 += (e2 - e3) * 0.16f; cp += (310 + 900 * eg) / RATE; if (cp > 1) cp -= 1; en = (e1 * (0.34f + 0.26f * eg + 0.20f * el) + (e2 - e3) * eg * (0.05f + 0.20f * el) * (0.7f + 0.3f * sinf(6.2832f * (float)cp))) * eo * 0.62f; }
            float s = wh + gr + ru + br + sw + en; m[i * 2] = s + amb + hiss; m[i * 2 + 1] = s + amb * 0.8f + hiss * 1.2f;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        // the woods answer: a long, dull echo off the trees
        for (int i = 0; i < N; i++) { size_t L = dl.size(); float eL = dl[dp], eR = dr[dp], t2 = dl[(dp + L / 3) % L], t3 = dr[(dp + L * 3 / 5) % L]; float inL = m[i * 2], inR = m[i * 2 + 1]; static float lp = 0, lq = 0; lp += (inL * 0.5f + eR * 0.42f - lp) * 0.22f; lq += (inR * 0.5f + eL * 0.42f - lq) * 0.22f; dl[dp] = lp; dr[dp] = lq; dp = (dp + 1) % L; float a = (inL + (eL + t2) * 0.30f) * vol, b = (inR + (eR + t3) * 0.30f) * vol; a = a / (1 + fabsf(a) * 0.45f) * 1.25f; b = b / (1 + fabsf(b) * 0.45f) * 1.25f; o[i * 2] = (short)(clampf(a, -1, 1) * 31000); o[i * 2 + 1] = (short)(clampf(b, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); dl.assign((size_t)(RATE * 0.23f), 0); dr.assign(dl.size(), 0); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        ok = true; memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = 0.5f, float pan = 0, float rate = 1) { if (!ok) return; pan = clampf(pan, -0.8f, 0.8f); Voice v = { &snd[id], 0, rate, gain * (1 - tmax(0.0f, pan)), gain * (1 + tmin(0.0f, pan)) }; EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs); }
};

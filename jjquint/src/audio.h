// audio.h - every sound is synthesised at startup and mixed by hand into waveOut, plus a little chiptune band
// (kick, snare, hats, square bass and lead) that plays live and speeds up with the game.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_SHOT, S_POP, S_HIT, S_JUMP, S_LAND, S_WIN, S_FAIL, S_TICK, S_UI, S_SPEEDUP, S_BOOM, S_WHOOSH, S_BOSS, S_STAR, S_FALL, S_GO, S_DING, S_OUCH, S_CRASH, S_BOING, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r, lp, zl; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, music, bpm; volatile int mode; u32 r;
    // the band
    double stepAcc; int step, bar; float kickE, snE, hatE, bassE, leadE, kickPh, bassPh, leadPh, bassF, leadF, lpB, hp1, hp0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float sq(float ph) { return ph - floorf(ph) < .5f ? 1.f : -1.f; }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void synth() {
        r = 4242; float a = 0, b = 0, c = 0;
        make(S_SHOT, .18f, [&](float t) { c += 2 * PI * (1400 * expf(-t * 22) + 180) / RATE; return (sinf(c) * .7f + sq(c / (2 * PI)) * .3f) * expf(-t * 18) + n() * expf(-t * 60) * .4f; }); c = 0;
        make(S_POP, .25f, [&](float t) { float x = n(); a += (x - a) * .5f; return (x - a * .5f) * expf(-t * 45) * 1.3f + sinf(2 * PI * 520 * t) * expf(-t * 30) * .5f; }); a = 0;
        make(S_HIT, .3f, [&](float t) { return (sinf(2 * PI * 1046 * t) + .6f * sinf(2 * PI * 1568 * t)) * expf(-t * 12) + n() * expf(-t * 80) * .5f; });
        make(S_JUMP, .25f, [&](float t) { c += 2 * PI * (220 + 600 * t) / RATE; return sq(c / (2 * PI)) * .5f * expf(-t * 8); }); c = 0;
        make(S_LAND, .15f, [&](float t) { a += (n() - a) * .1f; return a * expf(-t * 40) * 2 + sinf(2 * PI * (90 - 40 * t) * t) * expf(-t * 30); }); a = 0;
        make(S_WIN, .9f, [&](float t) { static const float M[5] = { 72, 76, 79, 84, 84 }; int k = tmin(4, (int)(t / .11f)); float tt = t - k * .11f; float f = mtof(M[k]); return (sq(f * t) * .35f + sinf(2 * PI * f * t) * .5f) * expf(-tt * (k == 4 ? 3 : 9)); });
        make(S_FAIL, 1.3f, [&](float t) { static const float M[4] = { 62, 61, 60, 59 }; int k = tmin(3, (int)(t / .26f)); float tt = t - k * .26f; float f = mtof(M[k]) * (k == 3 ? 1 + .02f * sinf(t * 40) : 1); c += 2 * PI * f / RATE; float s = 0; for (int h = 1; h < 6; h++) s += sinf(c * h) / h; a += (s - a) * .2f; return a * expf(-tt * (k == 3 ? 1.5f : 4)) ; }); a = c = 0;
        make(S_TICK, .08f, [&](float t) { return sinf(2 * PI * 1760 * t) * expf(-t * 60); });
        make(S_UI, .07f, [&](float t) { return sinf(2 * PI * 660 * t) * expf(-t * 50) + sinf(2 * PI * 1320 * t) * expf(-t * 80) * .3f; });
        make(S_SPEEDUP, 1.2f, [&](float t) { c += 2 * PI * (300 * powf(4.0f, t / 1.2f)) / RATE; return (sq(c / (2 * PI)) * .4f + sinf(c * 2) * .3f) * (.5f + .5f * sq(t * 12)) * tmin(1.0f, (1.2f - t) * 5); }); c = 0;
        make(S_BOOM, 1.0f, [&](float t) { float x = n(); a += (x - a) * (.05f + .3f * expf(-t * 15)); return a * expf(-t * 5) * 3 + sinf(2 * PI * (60 - 20 * t) * t) * expf(-t * 6) * 1.5f; }); a = 0;
        make(S_WHOOSH, .5f, [&](float t) { float x = n(), f = .05f + .25f * sinf(PI * t / .5f); a += f * (x - a - b * .3f); b += f * a; return a * sinf(PI * t / .5f); }); a = b = 0;
        make(S_BOSS, 1.6f, [&](float t) { c += 2 * PI * (110 + 30 * sinf(t * 18)) * (1 - t * .3f) / RATE; float s = 0; for (int h = 1; h < 8; h++) s += sinf(c * h) / h; return (s + n() * .3f) * tmin(1.0f, t * 10) * expf(-t * 1.5f); }); c = 0;
        make(S_STAR, .7f, [&](float t) { return (sinf(2 * PI * 1568 * t) + sinf(2 * PI * 2093 * t) * .7f + sinf(2 * PI * 2637 * t) * .5f * (t > .08f)) * expf(-t * 6); });
        make(S_FALL, 1.0f, [&](float t) { c += 2 * PI * (1200 * expf(-t * 2.2f)) / RATE; return sinf(c) * tmin(1.0f, t * 20) * (1 - t); }); c = 0;
        make(S_GO, .5f, [&](float t) { float f = t < .12f ? mtof(79) : mtof(84); return (sq(f * t) * .4f + sinf(2 * PI * f * t) * .4f) * expf(-fmodf(t, .12f) * 4) * tmin(1.0f, (.5f - t) * 8); });
        make(S_DING, 1.2f, [&](float t) { return (sinf(2 * PI * 1318 * t) + .5f * sinf(2 * PI * 2637 * t) * expf(-t * 3)) * expf(-t * 3); });
        make(S_CRASH, .9f, [&](float t) { float x = n(); a += (x - a) * .7f; float tink = 0; static const float F[5] = { 2310, 3170, 4020, 5260, 6650 }; for (int i = 0; i < 5; i++) tink += sinf(2 * PI * F[i] * t) * expf(-t * (9 + i * 3)) * (rnd01(r) > .4f ? 1.f : .3f); return (x - a) * expf(-t * 14) * 1.4f + tink * .35f + sinf(2 * PI * 180 * t) * expf(-t * 40) * .6f; }); a = 0;
        make(S_BOING, .6f, [&](float t) { c += 2 * PI * (120 + 500 * t * (1 + .3f * sinf(t * 60) * expf(-t * 4))) / RATE; return sinf(c) * expf(-t * 4) + sq(c / (2 * PI)) * .2f * expf(-t * 9); }); c = 0;
        make(S_OUCH, .35f, [&](float t) { c += 2 * PI * (500 - 900 * t) / RATE; return sq(c / (2 * PI)) * .5f * expf(-t * 7) + n() * expf(-t * 40) * .3f; }); c = 0;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void onStep() {
        static const int ROOT[4] = { 0, 9, 5, 7 }; static const int CH[4][3] = { { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 7 }, { 0, 4, 7 } };
        int s = step & 15, ch = (bar & 3); int root = 45 + ROOT[ch]; bool menu = mode == 0;
        if (s % 4 == 0 && !(menu && s == 8)) kickE = 1; if (!menu && (s == 4 || s == 12)) snE = 1; if (s % 2 == 0 || (!menu && (s & 1) && (step * 7 + bar) % 5 == 0)) hatE = s % 4 == 2 ? .8f : .45f;
        static const int BP[16] = { 0, 0, 12, 0, 0, 12, 0, 7, 0, 0, 12, 0, 7, 0, 12, 10 }; if (s % 2 == 0 || BP[s] == 12) { bassF = mtof((float)(root + (BP[s] == 10 ? 10 : BP[s] == 7 ? 7 : BP[s]) - 12)); bassE = 1; }
        u32 h = (u32)(bar * 131 + s * 7919 + (bar / 4) * 31); h ^= h >> 7; h *= 2654435761u; h ^= h >> 13;
        if ((s % 2 == 0 && (h & 3)) || (h % 11 == 0)) { int tone = CH[ch][(h >> 4) % 3] + 12 * (int)((h >> 9) & 1); leadF = mtof((float)(root + 24 + tone)); leadE = menu ? .6f : 1; }
    }
    void mixInto(short* o) {
        static float m[N * 2]; float mu = music;
        for (int i = 0; i < N; i++) {
            stepAcc += 1.0; double spStep = RATE * 60.0 / tmax(40.0f, (float)bpm) / 4.0; if (stepAcc >= spStep) { stepAcc -= spStep; step++; if ((step & 15) == 0) bar++; onStep(); }
            float dtS = 1.0f / RATE; kickPh += (50 + 120 * kickE * kickE) * dtS; float kick = sinf(2 * PI * kickPh) * kickE * kickE; kickE = tmax(0.0f, kickE - dtS * 7);
            float nz = n(); hp1 = nz - hp0; hp0 = nz; float sn = (nz * .7f + sinf(2 * PI * 190 * kickPh) * .3f) * snE * snE; snE = tmax(0.0f, snE - dtS * 9); float hat = hp1 * hatE * hatE * .5f; hatE = tmax(0.0f, hatE - dtS * 30);
            bassPh += bassF * dtS; float bs = (bassPh - floorf(bassPh)) * 2 - 1; lpB += (bs - lpB) * .08f; float bass = lpB * bassE; bassE = tmax(.0f, bassE - dtS * 4);
            leadPh += leadF * dtS; float ld = sq(leadPh) * .5f + sq(leadPh * 1.005f) * .5f; float lead = ld * leadE * leadE * .35f; leadE = tmax(0.0f, leadE - dtS * 5);
            float L = (kick * .9f + sn * .45f + hat * .6f + bass * .7f + lead * .55f) * mu * .55f, Rr = (kick * .9f + sn * .45f + hat * .4f + bass * .7f + lead * .45f) * mu * .55f;
            m[i * 2] = L; m[i * 2 + 1] = Rr;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; v.zl += (x - v.zl) * v.lp; m[i * 2] += v.zl * v.l; m[i * 2 + 1] += v.zl * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void reset() { stepAcc = 0; step = -1; bar = 0; kickE = snE = hatE = bassE = leadE = 0; kickPh = bassPh = leadPh = 0; bassF = 110; leadF = 440; lpB = hp1 = hp0 = 0; bpm = 112; mode = 0; }
    void init(float vol) {
        ok = false; volume = vol; music = 1; quit = false; reset(); InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float lp, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.lp = lp; v.zl = 0; v.delay = (int)(delay * RATE); EnterCriticalSection(&cs); if (voices.size() < 64) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, 1, rate, 0); }
    void at(int id, vec3 rel, vec3 right, float gain, float ref, float rate = 1) {
        float d = len(rel), g = gain * ref / (ref + d); if (g < 0.004f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.7f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1.0f + d * 0.02f), 0.08f, 1), rate, d / 343.0f);
    }
};

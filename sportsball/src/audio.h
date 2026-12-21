// audio.h - every sound is synthesized at startup and mixed by hand into waveOut: paddle, slate, leather, horn, organ,
// a crowd that never goes quiet and gets louder when it matters, and the menu theme (a small sequencer).
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CRACK, S_CLANK, S_SKIP, S_POP, S_WHOOSH, S_CHEER, S_AWW, S_HORN, S_THUD, S_UI, S_YES, S_TICK, S_CHIME, S_ORGAN, S_FRAME, S_CLAP, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, music, musicOn, crowd, excite; u32 r;
    float musicNow, crowdNow, exNow, bp[8][2], am[8], amT[8], bassLp, leadLp; double songT; float phB, phL, phO[4];

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { std::vector<float>& s = snd[id]; s.resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < s.size(); i++) { s[i] = f(i / (float)RATE); pk = tmax(pk, fabsf(s[i])); } size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 900.0f) / pk; }
    // a noise burst through three resonators, the shape of many throats at once
    void voices3(int id, float secs, float f1, float f2, float f3, float bend, float atk, float dec) {
        float z[3][2] = {}, w = 0; float F[3] = { f1, f2, f3 }; make(id, secs, [&](float t) { float x = n(), o = 0; w += (n() - w) * .002f; float k = 1 + bend * t / secs + w * 2;
            for (int i = 0; i < 3; i++) { float g = 2 * sinf(PI * tmin(9000.0f, F[i] * k) / RATE), q = .22f; z[i][0] += g * z[i][1]; float hp = x - z[i][0] - q * z[i][1]; z[i][1] += g * hp; o += z[i][1] / (1 + i * .5f); } return o * tmin(1.0f, t / atk) * expf(-tmax(0.0f, t - atk) * dec); }); }
    void synth() {
        r = 90210; float a = 0, b = 0;
        make(S_CRACK, .35f, [&](float t) { float x = n(); a += (x - a) * .5f; return (x - a) * expf(-t * 260) * 1.5f + sinf(2 * PI * 1150 * t) * expf(-t * 70) + .8f * sinf(2 * PI * 1830 * t) * expf(-t * 95) + .7f * sinf(2 * PI * 420 * t) * expf(-t * 40) + a * expf(-t * 45) * .6f; }); a = 0;
        make(S_CLANK, .2f, [&](float t) { a += (n() - a) * .25f; return a * expf(-t * 60) + sinf(2 * PI * 610 * t) * expf(-t * 55) * .8f; }); a = 0;
        make(S_SKIP, .22f, [&](float t) { float x = n(); a += (x - a) * .3f; return a * expf(-t * 120) * 1.6f + sinf(2 * PI * (520 - 900 * t) * t) * expf(-t * 60) + (x - a) * expf(-t * 300); }); a = 0;
        make(S_POP, .25f, [&](float t) { a += (n() - a) * .18f; return a * expf(-t * 50) * 2.4f + sinf(2 * PI * (190 - 250 * t) * t) * expf(-t * 38); }); a = 0;
        make(S_WHOOSH, .32f, [&](float t) { float f = .05f + .25f * sinf(PI * t / .32f); a += f * (n() - a - b * .4f); b += f * a; float e = sinf(PI * tmin(1.0f, t / .32f)); return a * e * e; }); a = b = 0;
        voices3(S_CHEER, 4.2f, 620, 1150, 2500, .12f, .35f, .75f); voices3(S_AWW, 1.8f, 420, 760, 1700, -.35f, .15f, 1.5f); voices3(S_CLAP, .1f, 1300, 1900, 2600, 0, .001f, 70);
        make(S_HORN, 2.2f, [&](float t) { float s = 0; static const float F[3] = { 233.1f, 293.7f, 349.2f }; for (int i = 0; i < 3; i++) for (int k = 1; k < 8; k++) s += sinf(2 * PI * F[i] * k * t * (1 + .0015f * sinf(t * 31))) / (k * .9f); a += (s - a) * .35f; return tanhf(a * .8f) * tmin(1.0f, t * 30) * (t > 1.7f ? expf(-(t - 1.7f) * 9) : 1.0f); }); a = 0;
        make(S_THUD, .3f, [&](float t) { a += (n() - a) * .06f; return a * expf(-t * 25) * 3 + sinf(2 * PI * (85 - 60 * t) * t) * expf(-t * 22); }); a = 0;
        make(S_UI, .06f, [&](float t) { return sinf(2 * PI * 1400 * t) * expf(-t * 90) + .4f * sinf(2 * PI * 2100 * t) * expf(-t * 120); });
        make(S_YES, .28f, [&](float t) { float f = t < .07f ? 660.f : 990.f; return (sinf(2 * PI * f * t) + .3f * sinf(4 * PI * f * t)) * expf(-fmodf(t, .07f) * (t < .07f ? 10 : 3)) * expf(-t * 9); });
        make(S_TICK, .05f, [&](float t) { return sinf(2 * PI * 2300 * t) * expf(-t * 140); });
        make(S_CHIME, 1.4f, [&](float t) { static const float F[3] = { 784, 988, 1319 }; float s = 0; for (int i = 0; i < 3; i++) if (t > i * .09f) { float u = t - i * .09f; s += (sinf(2 * PI * F[i] * u) + .3f * sinf(2 * PI * F[i] * 2.76f * u) * expf(-u * 9)) * expf(-u * 4); } return s; });
        make(S_FRAME, .8f, [&](float t) { return (sinf(2 * PI * 1760 * t) + .6f * sinf(2 * PI * 2637 * t) + .3f * sinf(2 * PI * 5274 * t) * expf(-t * 12)) * expf(-t * 7); });
        make(S_ORGAN, 3.0f, [&](float t) {   // a little stadium organ call: up the chord, down a step, land
            static const int M[8] = { 55, 59, 62, 67, 66, 62, 64, 67 }; static const float T[9] = { 0, .25f, .5f, .75f, 1.25f, 1.5f, 1.75f, 2.0f, 3 }; int i = 0; while (i < 7 && t >= T[i + 1]) i++; float u = t - T[i], d = T[i + 1] - T[i]; float s = 0;
            for (int h = 0; h < 2; h++) { float f = 440 * powf(2, (M[i] + h * 4 - 69 + 12) / 12.0f) * (1 + .004f * sinf(t * 40)); s += sinf(2 * PI * f * t) + .5f * sinf(4 * PI * f * t) + .35f * sinf(6 * PI * f * t) + .25f * sinf(PI * f * t); } return s * tmin(1.0f, u * 200) * tmin(1.0f, tmax(0.0f, d - u - .02f) * 90); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    static float hz(int m) { return 440 * powf(2, (m - 69) / 12.0f); }
    // the theme: 112 beats a minute, eight bars, bass and organ over a dry kit, a brass-ish lead every other pass
    float song(float& side) {
        static const int ROOT[8] = { 40, 40, 45, 45, 36, 38, 40, 38 }; static const int CH[8][3] = { {64,67,71},{64,67,74},{64,69,72},{61,64,69},{64,67,72},{62,66,69},{64,67,71},{62,66,69} };
        static const signed char LEAD[64] = { 76,0,0,74,76,0,79,0, 0,0,78,0,74,0,71,0, 72,0,0,71,72,0,76,0, 73,0,0,76,81,0,0,0, 79,0,0,76,72,0,76,0, 78,0,74,0,78,0,81,0, 83,0,0,0,79,0,76,0, 78,0,76,0,74,0,0,0 };
        static const u8 BASS[16] = { 1,0,0,1,0,0,1,0, 1,0,0,1,0,1,0,0 };
        double step = 60.0 / 112 / 4; double st = songT / step; int s16 = (int)st; float u = (float)((st - s16) * step); int bar = (s16 / 16) % 8, in = s16 % 16, pass = (s16 / 128) % 4; songT += 1.0 / RATE; if (songT > step * 512) songT -= step * 512;
        float o = 0; side = 0;
        int last = in; float ub = u; while (!BASS[last] && last > 0) { last--; ub += (float)step; } float fb = hz(ROOT[bar] + ((last == 6 || last == 13) ? 12 : 0)); phB += fb / RATE; if (phB > 1) phB -= 1; bassLp += ((phB * 2 - 1) - bassLp) * (.05f + .12f * expf(-ub * 14)); o += bassLp * .55f * expf(-ub * 3.5f);
        bool stab = in == 0 || in == 3 || in == 6 || in == 10 || in == 13; int ls = in; float us = u; while (!(ls == 0 || ls == 3 || ls == 6 || ls == 10 || ls == 13)) { ls--; us += (float)step; } (void)stab; float ch = 0; for (int k = 0; k < 3; k++) { phO[k] += hz(CH[bar][k]) / RATE; if (phO[k] > 1) phO[k] -= 1; ch += sinf(2 * PI * phO[k]) + .4f * sinf(4 * PI * phO[k]) + .25f * sinf(6 * PI * phO[k]); } side = ch * .05f * expf(-us * 7); o += ch * .07f * expf(-us * 7);
        if (pass & 1) { int e = (bar * 16 + in) / 2; float ul = u + (in & 1 ? (float)step : 0); int k = e; while (k > 0 && !LEAD[k]) { k--; ul += (float)step * 2; } if (LEAD[k]) { phL += hz(LEAD[k]) * (1 + .004f * sinf((float)songT * 34)) / RATE; if (phL > 1) phL -= 1; float x = (phL * 2 - 1); leadLp += (x - leadLp) * (.08f + .16f * tmin(1.0f, ul * 18)); o += leadLp * .22f * tmin(1.0f, ul * 60) * expf(-ul * 1.6f); } }
        int beat = in / 4; float bt = (float)((in % 4) * step) + u; if (beat == 0 || beat == 2) o += sinf(2 * PI * (48 * bt + 4.2f * (1 - expf(-bt * 28)))) * expf(-bt * 9) * .8f; else { float x = n(); o += (x * expf(-bt * 22) * .35f + sinf(2 * PI * 190 * bt) * expf(-bt * 30) * .4f); }
        if (in == 7 && pass > 0) o += sinf(2 * PI * 60 * u) * expf(-u * 14) * .4f; o += n() * expf(-u * (in % 4 == 2 ? 28 : 90)) * .07f; return o;
    }
    void mixInto(short* o) {
        static float m[N * 2]; static const float BF[8] = { 260, 390, 520, 700, 950, 1300, 1900, 2800 };
        for (int i = 0; i < N; i++) {
            float mt = music * musicOn; musicNow += (mt - musicNow) * .00008f; crowdNow += (crowd - crowdNow) * .00006f; exNow += (excite - exNow) * (excite > exNow ? .0002f : .00003f);
            float L = 0, R = 0; if (crowdNow > .001f) { float x = n(); for (int k = 0; k < 8; k++) { if (amT[k] <= 0) { amT[k] = .1f + rnd01(r) * .7f; } amT[k] -= 1.0f / RATE; if (amT[k] <= 0) am[k] = .3f + rnd01(r); bp[k][0] += .0f; float g = 2 * sinf(PI * BF[k] / RATE); static float z[8], lvl[8]; z[k] += g * bp[k][1]; float hp = x - z[k] - .5f * bp[k][1]; bp[k][1] += g * hp; lvl[k] += (am[k] - lvl[k]) * .0002f; float w = lvl[k] * (k < 3 ? .5f : .22f + .5f * exNow) * (k > 5 ? .5f : 1); float s = bp[k][1] * w; if (k & 1) { L += s; R += s * .45f; } else { R += s; L += s * .45f; } } float g = crowdNow * (.05f + .22f * exNow); L *= g; R *= g; }
            if (musicNow > .001f) { float sd, s = song(sd); L += (s + sd) * musicNow * .42f; R += (s - sd) * musicNow * .42f; }
            m[i * 2] = L; m[i * 2 + 1] = R;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * .5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void prep(float vol) { volume = vol; music = 1; musicOn = crowd = excite = 0; musicNow = crowdNow = exNow = 0; quit = false; memset(bp, 0, sizeof bp); memset(am, 0, sizeof am); memset(amT, 0, sizeof amT); bassLp = leadLp = phB = phL = 0; memset(phO, 0, sizeof phO); songT = 0; InitializeCriticalSection(&cs); synth(); }
    void init(float vol) {
        ok = false; prep(vol); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g, float rate = 1, float pan = 0, float delay = 0) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = g * (1 - tmax(0.0f, pan)); v.r = g * (1 + tmin(0.0f, pan)); v.delay = (int)(delay * RATE); EnterCriticalSection(&cs); if (voices.size() < 64) voices.push_back(v); LeaveCriticalSection(&cs); }
};

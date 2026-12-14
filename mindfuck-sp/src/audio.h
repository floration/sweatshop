// audio.h - every sound is synthesised at startup (after murk's mixer), and the score is played live by a little
// analogue-style synth in the mixer: a pulsing bass ostinato, a detuned pad and a cold bell, in the spirit of
// late-70s/early-80s synth horror scores. Beds (wind, surf, hum, drips, static) run under everything.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_STEP0, S_STEP1, S_STEP2, S_HARD0, S_HARD1, S_HARD2, S_SPLASH, S_PAPER, S_CLANK, S_LIFT, S_THUNK, S_STING, S_CARD, S_UI, S_LOST, S_RADIO, S_DENY, S_HEART, S_WHISPER, S_GROAN, S_DOOR, S_SNARL, S_SHOT, S_DRY, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r, lp, zl; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume; u32 r;
    // beds, set by the game every frame (0..1)
    volatile float windK, surfK, humK, genK, dripK, staticK, underK, musicK, dread, studioK;
    float w1, w2, w3, gust, s1, s2, sPh, h1, dr1, st1, ud1, ud2;
    // the synth
    double mt; int lastStep; float bassF, bassEnv, bassPh, padPh[6], padLp, bellPh, bellEnv, bellF, chordRoot; float mus;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 400.0f); snd[id][i] *= e / pk; } }
    void synth() {
        r = 99991; float a = 0, b = 0, c = 0;
        for (int k = 0; k < 3; k++) { a = b = 0; make(S_STEP0 + k, 0.28f, [&](float t) { float x = n(); a += (x - a) * (0.10f + k * 0.04f); b += (a - b) * 0.05f; return (a - b) * (expf(-t * 30) + 0.4f * expf(-fabsf(t - 0.06f) * 60)) + n() * 0.15f * expf(-t * 25); }); }
        for (int k = 0; k < 3; k++) { a = 0; make(S_HARD0 + k, 0.2f, [&](float t) { float x = n(); a += (x - a) * 0.35f; return (x - a) * expf(-t * 70) * 0.6f + sinf(2 * PI * (120 + k * 25) * t) * expf(-t * 45) + a * expf(-t * 30) * 0.8f; }); }
        a = b = 0; make(S_SPLASH, 0.4f, [&](float t) { float x = n(); a += (x - a) * 0.3f; b += (x - b) * 0.05f; return (x - a) * 0.5f * expf(-t * 12) + b * 2 * expf(-t * 8) * sinf(t * 90); });
        a = 0; make(S_PAPER, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.7f; float env = expf(-t * 6) * (0.5f + 0.5f * sinf(t * 70)) * (0.6f + 0.4f * sinf(t * 23)); return (x - a) * env; });
        auto click = [&](float t, float t0, float f, float d) { t -= t0; return t < 0 ? 0.0f : (n() * 0.7f + sinf(2 * PI * f * t) * 0.6f + sinf(2 * PI * f * 2.76f * t) * 0.3f) * expf(-t * d); };
        a = b = 0; make(S_CLANK, 1.4f, [&](float t) { float x = n(); a += (x - a) * 0.08f; return click(t, 0, 420, 9) * 1.4f + sinf(2 * PI * 211 * t) * expf(-t * 3) * 0.5f + sinf(2 * PI * 587 * t) * expf(-t * 5) * 0.3f + a * expf(-t * 4) + click(t, .35f, 900, 30) * .4f; });
        a = b = 0; make(S_LIFT, 4.0f, [&](float t) { float x = n(); a += (x - a) * 0.02f; float env = smooth(0, .4f, t) * (1 - smooth(3.4f, 4.0f, t)); float f = 55 + 8 * sinf(t * 2); return (sinf(2 * PI * f * t) * 0.5f + sinf(2 * PI * f * 2.02f * t) * 0.25f + a * 4) * env + click(t, 0, 600, 20) + click(t, 3.7f, 500, 18); });
        a = b = 0; make(S_THUNK, 3.0f, [&](float t) { float x = n(); a += (x - a) * 0.05f; float hum = sinf(2 * PI * 50 * t) + 0.5f * sinf(2 * PI * 100 * t) + 0.25f * sinf(2 * PI * 150 * t); return click(t, 0, 180, 12) * 2 + a * expf(-t * 6) * 3 + hum * smooth(.2f, 1.5f, t) * expf(-(t - 1.5f) * (t > 1.5f ? 1.5f : 0)) * 0.5f; });
        a = b = 0; make(S_STING, 3.5f, [&](float t) {   // a cluster stab, a downward smear and breath
            float env = expf(-t * 1.1f) * tmin(1.0f, t * 40); float v = 0; static const float F[5] = { 110, 116.5f, 155.6f, 164.8f, 233.1f }; for (int i = 0; i < 5; i++) { float ph = F[i] * t * (1 - 0.06f * t); v += (ph - floorf(ph)) * 2 - 1; }
            float x = n(); a += (x - a) * 0.1f; b += (v - b) * 0.08f; return b * env * 0.4f + a * expf(-t * 2) * 1.5f + sinf(2 * PI * 41 * t) * expf(-t * 1.5f) * 0.6f; });
        make(S_CARD, 0.2f, [&](float t) { return click(t, 0, 2200, 80) + click(t, .07f, 1700, 90) * .7f; });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 420 * t) * expf(-t * 60); });
        make(S_DENY, 0.5f, [&](float t) { return ((sinf(2 * PI * 180 * t) > 0 ? 1.0f : -1.0f) * 0.4f) * (t < .18f || (t > .25f && t < .43f) ? 1 : 0); });
        a = b = c = 0; make(S_LOST, 4.0f, [&](float t) {   // a tape slowing to a stop under a roar
            float sp = tmax(0.0f, 1 - t / 2.5f); static float ph = 0; ph += (220 * sp + 30) / RATE; float tone = sinf(2 * PI * ph) + 0.5f * sinf(2 * PI * ph * 1.5f);
            float x = n(); a += (x - a) * (0.02f + 0.3f * sp); b += (a - b) * 0.1f; return tone * sp * 0.6f + b * 3 * (0.4f + 0.6f * expf(-t)) + click(t, 2.6f, 120, 4) * 2; });
        a = b = 0; make(S_RADIO, 9.0f, [&](float t) {   // a numbers station: a music-box phrase, then flat tones in groups of five, under hiss
            float x = n(); a += (x - a) * 0.5f; float hiss = (x - a) * 0.25f + n() * 0.05f; float v = 0;
            static const float MEL[8] = { 659.3f, 587.3f, 523.3f, 493.9f, 523.3f, 440, 392, 440 };
            if (t < 2.4f) { int k = (int)(t / .3f); float tt = t - k * .3f; v = sinf(2 * PI * MEL[k & 7] * tt) * expf(-tt * 7) * 0.8f + sinf(2 * PI * MEL[k & 7] * 2 * tt) * expf(-tt * 11) * 0.25f; }
            else { float u = t - 2.6f; int g = (int)(u / 2.1f); float ug = u - g * 2.1f; int k = (int)(ug / .38f); float tk = ug - k * .38f; static const int D[15] = { 3, 7, 1, 1, 4, 0, 9, 2, 6, 6, 8, 3, 5, 0, 2 }; if (k < 5 && u > 0 && tk < .26f) { int d = D[(g * 5 + k) % 15]; v = sinf(2 * PI * (300 + d * 40) * tk) * 0.6f * tmin(1.0f, tk * 80) * tmin(1.0f, (.26f - tk) * 80); } }
            return v + hiss * (0.6f + 0.4f * sinf(t * 1.3f)); });
        make(S_HEART, 0.9f, [&](float t) { auto b_ = [&](float t0, float g) { float u = t - t0; return u < 0 ? 0.0f : sinf(2 * PI * 48 * u) * expf(-u * 22) * g; }; return b_(0, 1) + b_(.28f, .7f); });
        a = b = 0; make(S_WHISPER, 2.5f, [&](float t) { float x = n(); a += (x - a) * 0.6f; b += ((x - a) - b) * (0.15f + 0.1f * sinf(t * 11)); return b * (0.5f + 0.5f * sinf(t * 7.3f) * sinf(t * 3.1f)) * sinf(PI * t / 2.5f); });
        a = b = c = 0; make(S_GROAN, 2.2f, [&](float t) {   // a wet, low throat: a sawtooth with a wandering pitch through a sloppy formant
            float f = 72 + 14 * sinf(t * 2.3f) + 6 * sinf(t * 7.1f); c += f / RATE; float saw = (c - floorf(c)) * 2 - 1; float x = n();
            a += (saw + x * .35f - a) * (0.06f + 0.04f * sinf(t * 5)); b += (a - b) * 0.2f; return (a - b * .6f) * sinf(PI * tmin(1.0f, t / 2.2f)) * (0.7f + 0.3f * sinf(t * 31)); });
        a = b = c = 0; make(S_SNARL, 1.1f, [&](float t) {
            float f = 140 - 50 * t; c += f / RATE; float saw = (c - floorf(c)) * 2 - 1; float x = n(); a += (saw * .8f + x * .6f - a) * 0.25f; b += (x - b) * 0.08f;
            return a * tmin(1.0f, t * 30) * expf(-t * 1.8f) + b * 2 * expf(-t * 3); });
        a = b = 0; make(S_DOOR, 1.6f, [&](float t) {   // a steel door: latch, a long hinge creak, a shut
            float creak = 0; if (t > .12f && t < 1.0f) { float f = 300 + 180 * sinf(t * 9); c += f / RATE; creak = ((c - floorf(c)) < .12f ? 1.0f : -.1f) * .35f * sinf(PI * (t - .12f) / .88f); }
            return click(t, 0, 1400, 60) + creak + click(t, 1.15f, 160, 10) * 1.6f; });
        a = b = 0; make(S_SHOT, 2.6f, [&](float t) {   // a crack, a thump, and the cliffs throwing it back
            float x = n(); a += (x - a) * 0.18f; b += (a - b) * 0.03f; float crack = x * expf(-t * 90) * 1.6f, body = a * expf(-t * 14) * 2.2f + sinf(2 * PI * 62 * t) * expf(-t * 18) * 1.2f;
            float echo = 0; for (int k = 1; k <= 3; k++) { float u = t - k * .31f; if (u > 0) echo += b * expf(-u * 6) * (1.6f / k); }
            return crack + body + echo + b * expf(-t * 1.6f) * 1.5f; });
        make(S_DRY, 0.15f, [&](float t) { return click(t, 0, 2600, 120) * .8f + click(t, .05f, 1900, 140) * .5f; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    float synthSample() {   // the score: 96 bpm, eighth-note bass pulse in A minor, a pad that changes chord every two bars, a bell now and then
        const double eighth = 60.0 / 96.0 / 2.0; mt += 1.0 / RATE; int step = (int)(mt / eighth);
        static const int BASS[16] = { 33, 33, 45, 33, 33, 33, 44, 33, 29, 29, 41, 29, 31, 31, 43, 28 };
        static const int CH[4][3] = { {57, 60, 64}, {53, 57, 60}, {50, 53, 57}, {52, 56, 59} };
        static const int BELL[8] = { 76, 74, 72, 69, 72, 71, 68, 64 };
        int bar = step / 8, chord = (bar / 2) & 3;
        if (step != lastStep) { lastStep = step; bassF = mtof((float)BASS[step & 15] - (studioK > .5f ? 0 : 0)); bassEnv = 1; if ((step % 3 == 0 && rnd01(r) < 0.18f + dread * 0.3f) || (step % 16 == 0)) { bellF = mtof((float)BELL[(step / 3 + bar) & 7]); bellEnv = 1; } chordRoot = (float)chord; }
        float sec = (float)(mt - step * eighth);
        // bass: saw through a decaying lowpass
        bassPh += bassF / RATE; bassPh -= floorf(bassPh); float saw = bassPh * 2 - 1; bassEnv *= 0.99985f; float cut = 0.02f + 0.18f * expf(-sec * 9) * (0.6f + dread * 0.6f); static float bl = 0, bl2 = 0; bl += (saw - bl) * cut; bl2 += (bl - bl2) * cut; float bass = bl2 * bassEnv * 1.1f;
        // pad: two detuned saws per chord note
        float pad = 0; for (int i = 0; i < 3; i++) { float f = mtof((float)CH[(int)chordRoot][i] - 12); for (int k = 0; k < 2; k++) { float& ph = padPh[i * 2 + k]; ph += f * (k ? 1.004f : 0.996f) / RATE; ph -= floorf(ph); pad += ph * 2 - 1; } }
        padLp += (pad * 0.15f - padLp) * (0.012f + 0.01f * sinf((float)mt * 0.3f));
        bellPh += bellF / RATE; bellPh -= floorf(bellPh); bellEnv *= 0.99992f; float bell = (sinf(2 * PI * bellPh) + 0.4f * sinf(2 * PI * bellPh * 2.76f) * bellEnv) * bellEnv * bellEnv * 0.35f;
        return bass * (0.6f + 0.4f * dread) + padLp * 0.9f + bell;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        for (int i = 0; i < N; i++) {
            float x = n(); gust += (n() * 0.5f + 0.5f - gust) * 0.00006f; float f = 0.006f + 0.02f * gust; w1 += (x - w1) * f; w2 += (w1 - w2) * f * 1.6f; w3 += (x - w3) * 0.05f; float wind = w2 * 0.45f + (w3 - w1) * 0.003f;
            sPh += 1.0f / RATE; float swell = 0.5f + 0.5f * sinf(sPh * 0.9f) * sinf(sPh * 0.37f + 1); float y = n(); s1 += (y - s1) * (0.05f + 0.1f * swell); s2 += (s1 - s2) * 0.02f; float surf = (s1 - s2) * (0.3f + 0.7f * swell * swell);
            float hum = (sinf(2 * PI * 50 * sPh) * 0.6f + sinf(2 * PI * 100 * sPh) * 0.3f + sinf(2 * PI * 150 * sPh) * 0.15f) * (0.8f + 0.2f * sinf(sPh * 3));
            float gen = (sinf(2 * PI * 37 * sPh) * 0.5f + ((fmodf(sPh * 74, 1.0f)) * 2 - 1) * 0.12f) * (0.85f + 0.15f * sinf(sPh * 9));
            float drip = 0; dr1 *= 0.9992f; if (rnd01(r) < 0.00004f * dripK) dr1 = 1; drip = sinf(2 * PI * (900 + 600 * dr1) * sPh) * dr1 * dr1 * 0.3f;
            st1 += (n() - st1) * 0.6f; float stat = (n() - st1) * 0.3f * (0.6f + 0.4f * (rnd01(r) < 0.002f ? 1 : 0));
            ud1 += (n() - ud1) * 0.003f; ud2 += (ud1 - ud2) * 0.01f; float under = ud2 * 6 + sinf(2 * PI * 31 * sPh) * 0.08f;
            float mus = musicK > 0.001f ? synthSample() * musicK : 0;
            float L = wind * 0.7f * windK + surf * 0.5f * surfK + hum * 0.05f * humK + gen * 0.08f * genK + drip * dripK + stat * staticK + under * 0.35f * underK + mus * 0.32f;
            float R = wind * 0.6f * windK + surf * 0.45f * surfK + hum * 0.05f * humK + gen * 0.08f * genK + drip * dripK * .7f + stat * staticK + under * 0.35f * underK + mus * 0.32f;
            m[i * 2] = L; m[i * 2 + 1] = R;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; v.zl += (x - v.zl) * v.lp; m[i * 2] += v.zl * v.l; m[i * 2 + 1] += v.zl * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.6f) * 1.25f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol) {
        ok = false; volume = vol; quit = false; windK = surfK = humK = genK = dripK = staticK = underK = musicK = dread = studioK = 0; w1 = w2 = w3 = s1 = s2 = sPh = h1 = dr1 = st1 = ud1 = ud2 = 0; gust = .4f;
        mt = 0; lastStep = -1; bassF = 55; bassEnv = 0; bassPh = 0; memset(padPh, 0, sizeof padPh); padLp = 0; bellPh = 0; bellEnv = 0; bellF = 440; chordRoot = 0; mus = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float lp, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.lp = lp; v.zl = 0; v.delay = (int)(delay * RATE); EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, 1, rate, 0); }
    void at(int id, vec3 rel, vec3 right, float gain, float ref, float rate = 1) {
        float d = len(rel), g = gain * ref / (ref + d); if (g < 0.004f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.75f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, clampf(1.0f / (1.0f + d * 0.018f), 0.06f, 1), rate, 0);
    }
};

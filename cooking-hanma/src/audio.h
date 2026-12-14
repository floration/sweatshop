// audio.h - every sound is synthesised at startup and the music is sequenced live in the mixer: a bouncy marimba tune
// for Hanma's kitchen, the same tune on a broken music box once things go wrong, and a drone with a heartbeat for the end.
// Beds mixed underneath: the fridge hum, a simmering pot, a sizzling pan, rain on the window, the drone, and tinnitus.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CHOP, S_CHOPWET, S_MISS, S_CRACK, S_SPLAT, S_PLOP, S_WHISK, S_FLIP, S_SHAKE, S_DING, S_GREAT, S_FANFARE, S_BAD, S_STING, S_HEART,
           S_THUNDER, S_SCREAM, S_LAUGH, S_UI, S_UI2, S_FLICK, S_SWOOSH, S_GULP, S_SLAM, S_CLANG, S_SNIP, S_BOIL,
           I_MAR, I_BASS, I_BOX, I_SHAKER, I_KICK, I_VOX, I_VOXBAD, I_PAD, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, musicVol; u32 r;
    volatile float humK, simmerK, sizzleK, rainK, droneK, tinnK, musicK; volatile int song;
    float h1, h2, hPh, r1, r2, d1, d2, dPh[4], tPh, sz1, bub, bubF, bubPh; int curSong; double musT, nextT; int stepN;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void synth() {
        r = 12345; float a = 0, b = 0, c = 0, d = 0;
        // a crisp chop: a wooden knock and a vegetable crunch
        a = 0; make(S_CHOP, 0.22f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return sinf(2 * PI * 180 * t) * expf(-t * 40) * 1.2f + sinf(2 * PI * 420 * t) * expf(-t * 70) * 0.5f + (x - a) * expf(-t * 35) * 0.9f; });
        // the wrong chop: a wet, meaty crunch with a bone snap
        a = b = 0; make(S_CHOPWET, 0.6f, [&](float t) { float x = n(); a += (x - a) * 0.08f; b += (a - b) * 0.3f; float snap = t < 0.02f ? n() * 1.5f : 0; float sq = (a - b) * expf(-t * 7) * 5 * (0.6f + 0.4f * sinf(t * 90)); return sinf(2 * PI * 120 * t) * expf(-t * 30) + snap + sq; });
        make(S_MISS, 0.12f, [&](float t) { return sinf(2 * PI * 300 * t) * expf(-t * 60) + n() * expf(-t * 120) * 0.3f; });
        a = 0; make(S_CRACK, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.7f; float cr = 0; for (int k = 0; k < 4; k++) { float u = t - k * 0.018f; if (u > 0) cr += (x - a) * expf(-u * 200); } return cr + sinf(2 * PI * 1400 * t) * expf(-t * 90) * 0.3f; });
        a = 0; make(S_SPLAT, 0.4f, [&](float t) { float x = n(); a += (x - a) * (0.05f + 0.3f * expf(-t * 20)); return a * expf(-t * 9) * 3 + sinf(2 * PI * (200 - 150 * t) * t) * expf(-t * 15) * 0.5f; });
        a = 0; make(S_PLOP, 0.35f, [&](float t) { a += (300 + 900 * expf(-t * 25)) / RATE; return sinf(2 * PI * a) * expf(-t * 14) + n() * expf(-t * 60) * 0.2f; });
        a = b = 0; make(S_WHISK, 0.18f, [&](float t) { float x = n(); a += (x - a) * 0.35f; b += (a - b) * 0.35f; return (a - b) * sinf(PI * t / 0.18f) * 2; });
        a = b = 0; make(S_FLIP, 0.35f, [&](float t) { float x = n(); float f = 0.02f + 0.3f * sinf(PI * t / 0.35f); a += (x - a) * f; b += (a - b) * f; return (a - b) * sinf(PI * t / 0.35f) * 3; });
        a = 0; make(S_SHAKE, 0.12f, [&](float t) { float x = n(); a += (x - a) * 0.6f; float g = 0; for (int k = 0; k < 5; k++) { float u = t - k * 0.02f; if (u > 0) g += expf(-u * 150); } return (x - a) * g * 0.6f; });
        make(S_DING, 0.6f, [&](float t) { return (sinf(2 * PI * 1318 * t) + 0.4f * sinf(2 * PI * 2637 * t) * expf(-t * 8)) * expf(-t * 6); });
        make(S_GREAT, 1.0f, [&](float t) { static const float NT[5] = { 77, 81, 84, 89, 93 }; float s = 0; for (int k = 0; k < 5; k++) { float u = t - k * 0.06f; if (u < 0) continue; float f = mtof(NT[k]); s += (sinf(2 * PI * f * u) + 0.3f * sinf(4 * PI * f * u) * expf(-u * 10)) * expf(-u * 5); } return s; });
        make(S_FANFARE, 2.2f, [&](float t) { static const float NT[7] = { 72, 76, 79, 84, 79, 84, 88 }; static const float TT[7] = { 0, .12f, .24f, .36f, .6f, .72f, .84f }; float s = 0;
            for (int k = 0; k < 7; k++) { float u = t - TT[k]; if (u < 0) continue; float f = mtof(NT[k]); float e = expf(-u * (k == 6 ? 1.5f : 5)); s += (sinf(2 * PI * f * u) + 0.5f * sinf(2 * PI * f * 2 * u) * expf(-u * 6) + 0.25f * sinf(2 * PI * f * 3 * u) * expf(-u * 9)) * e; }
            return s; });
        a = 0; make(S_BAD, 0.8f, [&](float t) { float f = t < 0.3f ? 300.0f : 240.0f; a += f / RATE; float sq = fmodf(a, 1.0f) < 0.5f ? 1.0f : -1.0f; return sq * 0.4f * (t < 0.3f ? 1 - smooth(0.25f, 0.3f, t) : 1 - smooth(0.6f, 0.8f, t)); });
        // the horror hit: a sub boom and a screech of detuned strings
        { float p[6] = { 0 }; a = 0; make(S_STING, 3.0f, [&](float t) { a += (40 + 30 * expf(-t * 3)) / RATE; float s = sinf(2 * PI * a) * expf(-t * 1.2f) * 1.2f;
            for (int k = 0; k < 6; k++) { p[k] += (mtof(84 + k * 0.37f + (k % 2) * 1.0f) * (1 + 0.01f * sinf(t * (5 + k)))) / RATE; s += ((p[k] - floorf(p[k])) * 2 - 1) * 0.12f * expf(-t * 0.9f) * tmin(1.0f, t * 30); }
            return s + n() * expf(-t * 8) * 0.4f; }); }
        make(S_HEART, 0.6f, [&](float t) { auto th = [&](float u) { return u < 0 ? 0.0f : sinf(2 * PI * (50 + 30 * expf(-u * 20)) * u) * expf(-u * 18); }; return th(t) + th(t - 0.22f) * 0.7f; });
        a = b = 0; make(S_THUNDER, 4.0f, [&](float t) { float x = n(); a += (x - a) * 0.02f; b += (a - b) * 0.05f; float rum = 0.4f + 0.6f * vnoise(t * 8, 0, 3); return (a * 3 + b * 2) * expf(-t * 0.8f) * rum * tmin(1.0f, t * 8) + (t < 0.15f ? n() * (0.15f - t) * 4 : 0); });
        // Hanma, screaming: a buzzy voice through moving formants, ring-modulated, clipped
        { float ph = 0, f1 = 0, f1v = 0, f2 = 0, f2v = 0;
          make(S_SCREAM, 1.8f, [&](float t) { float f0 = 380 + 160 * sinf(t * 3) + 40 * sinf(t * 37); ph += f0 / RATE; float src = (ph - floorf(ph)) * 2 - 1 + n() * 0.3f;
            auto res = [&](float& y, float& yv, float x, float F) { float w = 2 * PI * F / RATE, q = 0.08f; yv += (x - y) * w * w - yv * q * 2 * w; y += yv; return y; };
            float o = res(f1, f1v, src, 800 + 100 * sinf(t * 5)) * 0.6f + res(f2, f2v, src, 1300 + 300 * sinf(t * 4)) * 0.5f; o *= 1 + 0.6f * sinf(2 * PI * 47 * t); o = o / (1 + fabsf(o));
            return o * tmin(1.0f, t * 20) * (1 - smooth(1.2f, 1.8f, t)); }); }
        { float ph = 0, f1 = 0, f1v = 0, f2 = 0, f2v = 0;
          make(S_LAUGH, 2.2f, [&](float t) { int syl = (int)(t / 0.22f); float u = t - syl * 0.22f; float f0 = 260 - syl * 18 + 30 * expf(-u * 10); ph += f0 / RATE; float src = (ph - floorf(ph)) * 2 - 1;
            auto res = [&](float& y, float& yv, float x, float F) { float w = 2 * PI * F / RATE, q = 0.07f; yv += (x - y) * w * w - yv * q * 2 * w; y += yv; return y; };
            float o = res(f1, f1v, src, 750) * 0.6f + res(f2, f2v, src, 1200) * 0.4f + n() * 0.15f * expf(-u * 30); float env = smooth(0.0f, 0.02f, u) * (1 - smooth(0.12f, 0.2f, u)); return o * env * (1 - smooth(1.8f, 2.2f, t)); }); }
        make(S_UI, 0.07f, [&](float t) { return sinf(2 * PI * 1046 * t) * expf(-t * 50); });
        make(S_UI2, 0.2f, [&](float t) { float f = t < 0.07f ? 784.0f : 1175.0f; return (sinf(2 * PI * f * t) + 0.3f * sinf(4 * PI * f * t)) * expf(-fmodf(t, 0.07f) * 22); });
        a = 0; make(S_FLICK, 0.35f, [&](float t) { float g = (fmodf(t, 0.07f) < 0.03f) ? 1.0f : 0.2f; return (sinf(2 * PI * 120 * t) * 0.5f + n() * 0.5f) * g * expf(-t * 6); });
        a = b = 0; make(S_SWOOSH, 0.4f, [&](float t) { float x = n(); float f = 0.03f + 0.2f * sinf(PI * t / 0.4f); a += (x - a) * f; b += (a - b) * f; return (a - b) * sinf(PI * t / 0.4f) * 3; });
        a = 0; make(S_GULP, 0.3f, [&](float t) { a += (120 + 400 * t) / RATE; return sinf(2 * PI * a) * sinf(PI * t / 0.3f); });
        a = 0; make(S_SLAM, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.2f; return sinf(2 * PI * 70 * t) * expf(-t * 10) * 1.5f + a * expf(-t * 20) * 2 + sinf(2 * PI * 900 * t) * expf(-t * 40) * 0.3f; });
        make(S_CLANG, 1.2f, [&](float t) { return (sinf(2 * PI * 610 * t) + 0.7f * sinf(2 * PI * 1593 * t) + 0.5f * sinf(2 * PI * 2381 * t) + 0.3f * sinf(2 * PI * 3720 * t)) * expf(-t * 4); });
        make(S_SNIP, 0.08f, [&](float t) { return n() * expf(-t * 90) + sinf(2 * PI * 2400 * t) * expf(-t * 70) * 0.4f; });
        make(S_BOIL, 0.12f, [&](float t) { return sinf(2 * PI * (300 + 600 * t) * t) * sinf(PI * t / 0.12f); });
        // instruments
        make(I_MAR, 0.7f, [&](float t) { float f = 440; return (sinf(2 * PI * f * t) + 0.25f * sinf(2 * PI * f * 3.9f * t) * expf(-t * 25) + 0.1f * sinf(2 * PI * f * 9.2f * t) * expf(-t * 60)) * tmin(1.0f, t * 500) * expf(-t * 7); });
        make(I_BASS, 0.9f, [&](float t) { float f = 55; return (sinf(2 * PI * f * t) + 0.4f * sinf(4 * PI * f * t) * expf(-t * 5) + 0.2f * sinf(6 * PI * f * t) * expf(-t * 9)) * tmin(1.0f, t * 200) * expf(-t * 3.5f); });
        make(I_BOX, 2.5f, [&](float t) { float f = 880; return (sinf(2 * PI * f * t) + 0.35f * sinf(2 * PI * f * 2.76f * t) * expf(-t * 3) + 0.15f * sinf(2 * PI * f * 5.4f * t) * expf(-t * 6)) * tmin(1.0f, t * 800) * expf(-t * 1.6f); });
        a = 0; make(I_SHAKER, 0.08f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (x - a) * tmin(1.0f, t * 150) * expf(-t * 50); });
        a = 0; make(I_KICK, 0.3f, [&](float t) { a += (48 + 90 * expf(-t * 35)) / RATE; return sinf(2 * PI * a) * expf(-t * 12); });
        { float ph = 0, f1 = 0, f1v = 0, f2 = 0, f2v = 0;   // one syllable of Hanma's chatter at 220 Hz: "ma"
          make(I_VOX, 0.11f, [&](float t) { ph += (220 * (1 + 0.15f * expf(-t * 30))) / RATE; float src = (ph - floorf(ph)) * 2 - 1;
            auto res = [&](float& y, float& yv, float x, float F) { float w = 2 * PI * F / RATE, q = 0.09f; yv += (x - y) * w * w - yv * q * 2 * w; y += yv; return y; };
            float F1 = lerpf(350, 800, smooth(0.0f, 0.04f, t)), F2 = lerpf(1000, 1250, smooth(0.0f, 0.04f, t));
            return (res(f1, f1v, src, F1) * 0.6f + res(f2, f2v, src, F2) * 0.4f) * smooth(0.0f, 0.015f, t) * (1 - smooth(0.07f, 0.11f, t)); }); }
        { float ph = 0, f1 = 0, f1v = 0;
          make(I_VOXBAD, 0.16f, [&](float t) { ph += (110 * (1 + 0.3f * sinf(t * 80))) / RATE; float src = (ph - floorf(ph)) * 2 - 1 + n() * 0.4f;
            float w = 2 * PI * 600 / RATE, q = 0.1f; f1v += (src - f1) * w * w - f1v * q * 2 * w; f1 += f1v; float o = f1 * (1 + 0.8f * sinf(2 * PI * 33 * t)); o = o / (1 + fabsf(o) * 0.5f);
            return o * smooth(0.0f, 0.02f, t) * (1 - smooth(0.11f, 0.16f, t)); }); }
        { float p[3] = { 0 }; make(I_PAD, 3.0f, [&](float t) { float s = 0; for (int k = 0; k < 3; k++) { p[k] += 220 * (1 + (k - 1) * 0.004f) / RATE; s += sinf(2 * PI * p[k]) + 0.3f * sinf(4 * PI * p[k]); } return s * smooth(0.0f, 0.8f, t) * (1 - smooth(2.0f, 3.0f, t)); }); }
        (void)c; (void)d;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    // ------------------------------------------------------------ the music
    void note(int id, float midi, float base, float g, float delay, float pan = 0) { float k = g * musicVol * musicK; if (k < 0.002f) return; addLocked(id, k * sqrtf(0.5f * (1 - pan)) * 1.4f, k * sqrtf(0.5f * (1 + pan)) * 1.4f, mtof(midi) / base, delay); }
    float stepLen() const { static const float BPM[5] = { 132, 132, 66, 60, 76 }; return 60.0f / BPM[curSong < 0 ? 0 : curSong % 5] / 2.0f; }
    void playStep(int st, float dly) {
        static const int MEL[32] = { 77, 81, 84, 81, 79, 0, 76, 0,   77, 0, 81, 79, 77, 74, 72, 0,   74, 77, 81, 77, 79, 81, 82, 0,   81, 79, 77, 76, 77, 0, 0, 0 };
        static const int ROOT[4] = { 41, 46, 38, 36 }; static const bool MIN[4] = { false, false, true, false };
        int bar = (st / 8) % 4, s = st % 8, loop = st / 32; float MA = 440, BA = 55, BX = 880;
        int rt = ROOT[bar]; int third = MIN[bar] ? 3 : 4;
        if (curSong == 0 || curSong == 1) {   // Hanma's kitchen: marimba tune, plucky bass, shaker
            int m = MEL[st % 32];
            if (curSong == 1 && loop % 2 == 1 && m) m += (s % 2 ? 12 : 0);
            if (m) note(I_MAR, (float)m, MA, 0.32f, dly, 0.15f);
            if (m && s % 2 == 0) note(I_MAR, (float)(m - 12), MA, 0.10f, dly + 0.01f, -0.2f);
            if (s == 0 || s == 3 || s == 4 || s == 6) note(I_BASS, (float)(rt + (s == 4 ? 7 : s == 6 ? 12 : 0)), BA, 0.5f, dly);
            if (s % 2 == 1) { int ch[3] = { rt + 24, rt + 24 + third, rt + 31 }; for (int k = 0; k < 3; k++) note(I_MAR, (float)ch[k], MA, 0.07f, dly + k * 0.008f, -0.4f); }
            note(I_SHAKER, 69, 440, s % 2 ? 0.08f : 0.12f, dly, 0.35f); if (s == 0 || s == 4) note(I_KICK, 69, 440, 0.25f, dly);
        } else if (curSong == 2) {   // the same tune on a music box that is coming apart: minor, slow, notes missing and wrong
            int m = MEL[st % 32]; float h = hashf(st, 5, 91);
            if (m && h > 0.18f) { int mm = m; if (mm % 12 == 9 || mm % 12 == 4) mm -= 1; float det = (hashf(st, 6, 92) - 0.5f) * 0.6f; note(I_BOX, mm + det, BX, 0.22f, dly + hashf(st, 7, 93) * 0.04f, 0.2f); }
            if (s == 0) note(I_PAD, (float)(rt + 12), 220, 0.12f, dly);
        } else if (curSong == 3) {   // the end: almost nothing. A bell that is too low, now and then
            if (s == 0 && bar % 2 == 0) note(I_BOX, (float)(rt + 24 + (hashf(st, 8, 94) < 0.5f ? 1 : 6)), BX, 0.18f, dly);
            if (s == 4 && hashf(st, 9, 95) < 0.35f) note(I_BOX, (float)(rt + 37), BX, 0.08f, dly, 0.5f);
        } else if (curSong == 4) {   // the ending: Hanma's tune again, sweet and slow, on the music box
            int m = MEL[st % 32]; if (m) note(I_BOX, (float)m - 12, BX, 0.25f, dly, -0.1f); if (s == 0) note(I_PAD, (float)(rt + 12), 220, 0.1f, dly);
        }
    }
    void sequence() {
        if (song != curSong) { curSong = song; stepN = 0; nextT = musT + 0.05; }
        double end = musT + (double)N / RATE; if (curSong < 0) { musT = end; nextT = end; return; }
        float sl = stepLen(); float swing = curSong <= 1 ? 0.12f : 0.0f;
        while (nextT < end) { float dly = (float)(nextT - musT); if (dly < 0) dly = 0; playStep(stepN, dly); stepN++; nextT = musT + dly + sl * ((stepN % 2) ? (1 + swing) : (1 - swing)); }
        musT = end;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        EnterCriticalSection(&cs); sequence(); LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) {
            float dt = 1.0f / RATE;
            // fridge hum
            hPh += 60 * dt; float hum = sinf(2 * PI * hPh) * 0.5f + sinf(4 * PI * hPh) * 0.3f + sinf(6 * PI * hPh) * 0.1f;
            // rain: soft noise with a high hiss
            float x = n(); r1 += (x - r1) * 0.25f; r2 += (r1 - r2) * 0.04f; float rain = (r1 - r2) * 0.8f + (x - r1) * 0.15f;
            // drone: four slow-beating low saws, darkened
            float dr = 0; static const float DF[4] = { 41.2f, 41.6f, 61.7f, 82.0f }; for (int k = 0; k < 4; k++) { dPh[k] += DF[k] * dt; dr += (dPh[k] - floorf(dPh[k])) * 2 - 1; } d1 += (dr - d1) * 0.02f; d2 += (d1 - d2) * 0.05f;
            // tinnitus
            tPh += 6200 * dt; float tin = sinf(2 * PI * tPh) * (0.8f + 0.2f * sinf(hPh * 0.3f));
            // sizzle: crackles in hiss
            float y = n(); sz1 += (y - sz1) * 0.6f; float sizz = (y - sz1) * 0.25f * (rnd01(r) < 0.004f ? 6.0f : 1.0f);
            // simmer: little bubbles
            if (bub <= 0.001f && rnd01(r) < 6.0f / RATE) { bub = 1; bubF = 180 + 400 * rnd01(r); bubPh = 0; }
            float bb = 0; if (bub > 0.001f) { bub *= 0.9993f; bubPh += bubF * (1.8f - bub) * dt; bb = sinf(2 * PI * bubPh) * bub * bub; }
            float L = hum * 0.012f * humK + rain * 0.35f * rainK + d2 * 0.22f * droneK + tin * 0.05f * tinnK + sizz * 0.6f * sizzleK + bb * 0.12f * simmerK;
            float R = hum * 0.012f * humK + rain * 0.32f * rainK + d2 * 0.22f * droneK + tin * 0.045f * tinnK + sizz * 0.6f * sizzleK + bb * 0.1f * simmerK;
            m[i * 2] = L; m[i * 2 + 1] = R;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol, float mus) {
        ok = false; volume = vol; musicVol = mus; quit = false; humK = simmerK = sizzleK = rainK = droneK = tinnK = 0; musicK = 1; song = 0; curSong = -2;
        h1 = h2 = hPh = r1 = r2 = d1 = d2 = tPh = sz1 = bub = bubF = bubPh = 0; for (int k = 0; k < 4; k++) dPh[k] = 0; musT = nextT = 0; stepN = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void addLocked(int id, float l, float rr, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 80) voices.push_back(v); }
    void add(int id, float l, float rr, float rate, float delay) { if (!ok) return; EnterCriticalSection(&cs); addLocked(id, l, rr, rate, delay); LeaveCriticalSection(&cs); }
    void play(int id, float g, float rate = 1, float pan = 0, float delay = 0) { add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate, delay); }
};

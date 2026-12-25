// audio.h - every sound is synthesised at startup, and the music is sequenced live in the mixer from synthesised
// instruments (a Karplus-Strong ukulele, a round bass, a steel-drum bell, a square arp and a tiny drum kit), one tune
// per course: a swung garden ditty in C, a calypso in F, a minor-key night drive in A. Beds: birds, surf, crickets.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_PUTT, S_WALL, S_BUMP, S_CUP, S_SPLASH, S_SAND, S_LAND, S_BOOST, S_TELE, S_OOB, S_UI, S_UI2, S_CHEER, S_JINGLE, S_MEOW, S_CLANK, S_SAD, S_TICK, S_CLACK, S_SWAT,
           I_PLUCK, I_BASS, I_BELL, I_ARP, I_KICK, I_SNARE, I_HAT, I_SHAKER, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, musicVol; u32 r;
    volatile float birdK, surfK, cricketK, musicK; volatile int song;
    float s1, s2, sPh, bird, birdF, birdPh, crPh, crT, crGate; int curSong; double musT, nextT; int stepN;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void synth() {
        r = 12345; float a = 0, b = 0, c = 0, d = 0;
        make(S_PUTT, 0.15f, [&](float t) { return sinf(2 * PI * 1250 * t) * expf(-t * 90) * 0.6f + sinf(2 * PI * 520 * t) * expf(-t * 45) + n() * expf(-t * 400) * 0.6f; });
        a = 0; make(S_WALL, 0.2f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return sinf(2 * PI * 380 * t) * expf(-t * 35) + sinf(2 * PI * 830 * t) * expf(-t * 55) * 0.5f + a * expf(-t * 120) * 1.2f; });
        a = 0; make(S_BUMP, 0.45f, [&](float t) { float f = 170 + 520 * (1 - expf(-t * 11)) + 35 * sinf(t * 70); a += f / RATE; return sinf(2 * PI * a) * expf(-t * 6) + 0.3f * sinf(4 * PI * a) * expf(-t * 9); });
        make(S_CUP, 0.7f, [&](float t) { auto clk = [&](float t0, float f, float g) { float u = t - t0; return u < 0 ? 0.0f : (sinf(2 * PI * f * u) + 0.5f * sinf(2 * PI * f * 1.73f * u)) * expf(-u * 70) * g; };
            float u = t - 0.17f; float plunk = u < 0 ? 0.0f : sinf(2 * PI * (150 - 40 * u) * u) * expf(-u * 9) * 1.4f;
            return clk(0, 2300, .7f) + clk(.055f, 2000, .5f) + clk(.11f, 2500, .4f) + plunk; });
        a = b = 0; make(S_SPLASH, 0.9f, [&](float t) { float x = n(); float cut = 0.4f * expf(-t * 5) + 0.03f; a += (x - a) * cut; b += (a - b) * 0.5f; float bub = 0; for (int k = 0; k < 4; k++) { float u = t - 0.08f - k * 0.11f; if (u > 0) bub += sinf(2 * PI * (500 + k * 170 + 900 * u) * u) * expf(-u * 30) * 0.4f; } return b * tmin(1.0f, t * 200) * expf(-t * 4) * 2 + bub; });
        a = 0; make(S_SAND, 0.22f, [&](float t) { float x = n(); a += (x - a) * 0.06f; return a * expf(-t * 22) * 4 + n() * expf(-t * 60) * 0.2f; });
        a = 0; make(S_LAND, 0.16f, [&](float t) { float x = n(); a += (x - a) * 0.1f; return sinf(2 * PI * 95 * t) * expf(-t * 30) + a * expf(-t * 45) * 2; });
        a = b = c = 0; make(S_BOOST, 0.55f, [&](float t) { float x = n(); float f = 0.02f + 0.25f * t; a += (x - a) * f; b += (a - b) * f; c += (300 + 1400 * t) / RATE; float saw = (c - floorf(c)) * 2 - 1; float env = sinf(PI * t / 0.55f); return ((a - b) * 3 + saw * 0.25f) * env; });
        a = 0; make(S_TELE, 0.7f, [&](float t) { float f = 300 + 900 * t + 250 * sinf(t * 45); a += f / RATE; float env = sinf(PI * t / 0.7f); return (sinf(2 * PI * a) + 0.4f * sinf(6 * PI * a)) * env; });
        a = 0; make(S_OOB, 1.0f, [&](float t) { float f = 300 + 1100 * expf(-t * 2.5f); a += f / RATE; return sinf(2 * PI * a) * tmin(1.0f, t * 40) * (1 - smooth(0.7f, 1.0f, t)) * (0.85f + 0.15f * sinf(t * 38)); });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 880 * t) * expf(-t * 50); });
        make(S_UI2, 0.16f, [&](float t) { float f = t < 0.06f ? 660.0f : 990.0f; return (sinf(2 * PI * f * t) + 0.3f * sinf(4 * PI * f * t)) * expf(-fmodf(t, 0.06f) * 25); });
        make(S_TICK, 0.03f, [&](float t) { return sinf(2 * PI * 1800 * t) * expf(-t * 160); });
        make(S_CLACK, 0.12f, [&](float t) { return (sinf(2 * PI * 2650 * t) + 0.6f * sinf(2 * PI * 4100 * t) * expf(-t * 40)) * expf(-t * 85) + n() * expf(-t * 600) * 0.5f; });   // ball on ball
        a = b = 0; make(S_SWAT, 0.22f, [&](float t) { float x = n(); a += (x - a) * (0.35f - t); b += (a - b) * 0.2f; return (a - b) * 2.2f * sinf(PI * tmin(1.0f, t / 0.22f)) + sinf(2 * PI * 140 * t) * expf(-t * 40) * 0.5f; });   // a furry whump
        {   // a crowd: a dozen formant-filtered voices swelling, and claps
            float vf[12], vp[12], lp[12], bp1[12], bp2[12]; for (int k = 0; k < 12; k++) { vf[k] = 140 + 160 * rnd01(r); vp[k] = 0; lp[k] = bp1[k] = bp2[k] = 0; } a = 0;
            make(S_CHEER, 2.6f, [&](float t) { float s = 0; for (int k = 0; k < 12; k++) { vp[k] += (vf[k] * (1 + 0.15f * sinf(t * (3 + k) + k))) / RATE; float saw = (vp[k] - floorf(vp[k])) * 2 - 1; float x = saw * 0.5f + n() * 0.8f; float f = 0.06f + 0.05f * sinf(t * (2 + k * 0.3f) + k); bp1[k] += (x - bp1[k]) * f; bp2[k] += (bp1[k] - bp2[k]) * f; s += (bp1[k] - bp2[k]) * (0.6f + 0.4f * sinf(t * (1.3f + k * 0.2f) + k * 2)); }
                float env = tmin(1.0f, t * 6) * (1 - smooth(1.2f, 2.6f, t)); float clap = 0; float rate = 18 * (1 - smooth(0.5f, 2.4f, t)); if (rnd01(r) < rate / RATE) a = 1; a *= 0.9985f; clap = n() * a * a;
                return s * env * 0.25f + clap * 0.9f; }); }
        make(S_JINGLE, 1.6f, [&](float t) { static const float NT[4] = { 72, 76, 79, 84 }; float s = 0; for (int k = 0; k < 4; k++) { float u = t - k * 0.11f; if (u < 0) continue; float f = mtof(NT[k]); float env = expf(-u * (k == 3 ? 2.5f : 6)); s += (sinf(2 * PI * f * u) + 0.35f * sinf(2 * PI * f * 2.01f * u) * expf(-u * 8) + 0.2f * sinf(2 * PI * f * 3 * u) * expf(-u * 12)) * env; }
            float u = t - 0.5f; if (u > 0) for (int k = 0; k < 3; k++) s += sinf(2 * PI * mtof(NT[k] + 12) * u) * expf(-u * 2.2f) * 0.35f; return s; });
        {   // "meow": a buzzy source through two moving formants, ee -> ow
            float ph = 0, b1 = 0, b1v = 0, b2 = 0, b2v = 0;
            make(S_MEOW, 0.75f, [&](float t) { float f0 = t < 0.25f ? lerpf(480, 680, t / 0.25f) : lerpf(680, 420, (t - 0.25f) / 0.5f); ph += f0 / RATE; float src = (ph - floorf(ph)) * 2 - 1;
                float F1 = t < 0.2f ? 400.0f : lerpf(400, 750, smooth(0.2f, 0.45f, t)), F2 = t < 0.2f ? 2300.0f : lerpf(2300, 1100, smooth(0.2f, 0.5f, t));
                auto res = [&](float& y, float& yv, float x, float F) { float w = 2 * PI * F / RATE, q = 0.06f; yv += (x - y) * w * w - yv * q * 2 * w; y += yv; return y; };
                float o = res(b1, b1v, src, F1) * 0.6f + res(b2, b2v, src, F2) * 0.4f; return o * tmin(1.0f, t * 30) * (1 - smooth(0.55f, 0.75f, t)); }); }
        make(S_CLANK, 0.35f, [&](float t) { return (sinf(2 * PI * 523 * t) + 0.7f * sinf(2 * PI * 1347 * t) + 0.5f * sinf(2 * PI * 2211 * t)) * expf(-t * 18) + n() * expf(-t * 200) * 0.4f; });
        a = b = 0; make(S_SAD, 1.3f, [&](float t) { float f = t < 0.45f ? 233.1f : 207.7f; float u = t < 0.45f ? t : t - 0.45f; a += f * (1 - 0.03f * (t > 0.45f ? (t - .45f) : 0)) / RATE; float saw = (a - floorf(a)) * 2 - 1; float wah = 0.03f + 0.12f * (0.5f + 0.5f * sinf(u * 14 - 1.5f)); b += (saw - b) * wah; float env = tmin(1.0f, u * 20) * (t < 0.45f ? (1 - smooth(0.35f, 0.45f, t)) : (1 - smooth(1.0f, 1.3f, t))); return b * env; });
        // instruments
        { int L = 200; std::vector<float> dl(L); float p = 0; for (int i = 0; i < L; i++) { p += (n() - p) * 0.7f; dl[i] = p; } int idx = 0;
          make(I_PLUCK, 1.6f, [&](float t) { int j = (idx + 1) % L; float y = dl[idx]; dl[idx] = (dl[idx] + dl[j]) * 0.4985f; idx = j; return y * (1 + 0.3f * expf(-t * 30)); }); }
        make(I_BASS, 1.2f, [&](float t) { float f = 55; return (sinf(2 * PI * f * t) + 0.35f * sinf(4 * PI * f * t) * expf(-t * 4) + 0.15f * sinf(6 * PI * f * t) * expf(-t * 8)) * tmin(1.0f, t * 200) * expf(-t * 2.6f); });
        make(I_BELL, 1.3f, [&](float t) { float f = 440; return (sinf(2 * PI * f * t + 0.8f * sinf(2 * PI * f * 2 * t) * expf(-t * 6)) + 0.4f * sinf(2 * PI * f * 2.0f * t) * expf(-t * 5) + 0.2f * sinf(2 * PI * f * 3.01f * t) * expf(-t * 9)) * tmin(1.0f, t * 300) * expf(-t * 3.2f); });
        a = 0; make(I_ARP, 0.4f, [&](float t) { float f = 220; float sq = fmodf(f * t, 1.0f) < 0.5f ? 1.0f : -1.0f; a += (sq - a) * (0.05f + 0.4f * expf(-t * 14)); return a * expf(-t * 7) * tmin(1.0f, t * 400); });
        a = 0; make(I_KICK, 0.35f, [&](float t) { a += (45 + 110 * expf(-t * 30)) / RATE; return sinf(2 * PI * a) * expf(-t * 11); });
        a = b = 0; make(I_SNARE, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.5f; b += (a - b) * 0.12f; return (a - b) * expf(-t * 16) + sinf(2 * PI * 190 * t) * expf(-t * 30) * 0.4f; });
        a = 0; make(I_HAT, 0.07f, [&](float t) { float x = n(); a += (x - a) * 0.6f; return (x - a) * expf(-t * 55); });
        a = 0; make(I_SHAKER, 0.09f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (x - a) * tmin(1.0f, t * 150) * expf(-t * 45); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    // ------------------------------------------------------------ the music
    void note(int id, float midi, float base, float g, float delay, float pan = 0) { float k = g * musicVol * musicK; if (k < 0.002f) return; addLocked(id, k * sqrtf(0.5f * (1 - pan)) * 1.4f, k * sqrtf(0.5f * (1 + pan)) * 1.4f, mtof(midi) / base, delay); }
    float stepLen() const { static const float BPM[3] = { 104, 112, 116 }; return 60.0f / BPM[curSong % 3] / 2.0f; }
    void playStep(int st, float dly) {
        int bar = st / 8, s = st % 8, phrase = (bar / 4) % 4, pbar = bar % 4; u32 seed = (u32)(curSong * 1000 + (phrase == 2 ? 2 : 0) * 100 + pbar * 10 + s);
        const float PL = 220.5f, BA = 55, BE = 440, AR = 220;
        if (curSong == 0) {   // the garden: C  Am  F  G, swung, ukulele and a bell on top
            static const int ROOT[4] = { 0, -3, -7, -5 }; static const bool MIN[4] = { false, true, false, false }; int key = 60, rt = ROOT[pbar]; int third = MIN[pbar] ? 3 : 4;
            if (s == 0 || s == 4) note(I_BASS, (float)(key - 24 + rt + (s == 4 ? 7 : 0)), BA, 0.55f, dly);
            if (s == 7) note(I_BASS, (float)(key - 24 + rt + 12), BA, 0.3f, dly);
            if (s == 2 || s == 6 || s == 3) { int ch[3] = { rt, rt + third, rt + 7 }; for (int k = 0; k < 3; k++) note(I_PLUCK, (float)(key - 12 + ch[k] + 12), PL, s == 3 ? 0.12f : 0.2f, dly + k * 0.012f, -0.3f); }
            note(I_SHAKER, 69, 440, s % 2 ? 0.07f : 0.11f, dly, 0.3f); if (s == 0 || s == 4) note(I_KICK, 69, 440, 0.35f, dly); if (s == 2 || s == 6) note(I_SNARE, 69, 440, 0.13f, dly);
            static const int SC[5] = { 0, 2, 4, 7, 9 }; float h = hashf((int)seed, 3, 77); if ((s % 2 == 0 && h < 0.6f) || h < 0.22f) { int deg = (int)(hashf((int)seed, 9, 78) * 7); int nt = key + 12 + (deg >= 5 ? 12 + SC[deg - 5] : SC[deg]); if (s == 0) nt = key + 12 + rt + (rt < 0 ? 12 : 0); note(I_BELL, (float)nt, BE, 0.16f, dly, 0.25f); }
        } else if (curSong == 1) {   // the seaside: F  Bb  C  F, calypso bass, steel drum
            static const int ROOT[4] = { 0, 5, 7, 0 }; int key = 65, rt = ROOT[pbar];
            static const int BP[8] = { 1, 0, 0, 1, 1, 0, 1, 0 }; if (BP[s]) note(I_BASS, (float)(key - 24 + rt + (s == 3 || s == 6 ? 7 : 0) - (rt > 4 ? 12 : 0)), BA, 0.5f, dly);
            if (s % 2 == 1) { int ch[3] = { rt, rt + 4, rt + 7 }; for (int k = 0; k < 3; k++) note(I_PLUCK, (float)(key - 12 + ch[k] + (rt > 4 ? 0 : 12)), PL, 0.12f, dly + k * 0.01f, -0.35f); }
            note(I_SHAKER, 69, 440, 0.09f, dly, 0.35f); if (s == 0 || s == 3 || s == 4) note(I_KICK, 69, 440, 0.3f, dly); if (s == 6) note(I_SNARE, 69, 440, 0.12f, dly);
            static const int SC[5] = { 0, 2, 4, 7, 9 }; float h = hashf((int)seed, 4, 79); if (h < 0.55f) { int deg = (int)(hashf((int)seed, 8, 80) * 8); int nt = key + (deg >= 5 ? 12 + SC[deg - 5] : SC[deg]); note(I_BELL, (float)nt, BE, 0.2f, dly, 0.2f); if (h < 0.15f) note(I_BELL, (float)nt + 12, BE, 0.08f, dly + stepLen() * 0.5f, 0.2f); }
        } else {   // midnight: Am  F  C  G, square arps, driving
            static const int ROOT[4] = { 0, -4, 3, -2 }; static const bool MIN[4] = { true, false, false, false }; int key = 57, rt = ROOT[pbar]; int third = MIN[pbar] ? 3 : 4;
            note(I_BASS, (float)(key - 12 + rt + (s % 2 ? 12 : 0)), BA, s % 2 ? 0.28f : 0.45f, dly);
            static const int ARP[8] = { 0, 1, 2, 3, 2, 1, 0, 2 }; int ch[4] = { rt, rt + third, rt + 7, rt + 12 }; note(I_ARP, (float)(key + 12 + ch[ARP[s]]), AR, 0.11f, dly, (s % 2) ? 0.4f : -0.4f);
            if (s == 0 || s == 4) note(I_KICK, 69, 440, 0.45f, dly); if (s == 2 || s == 6) note(I_SNARE, 69, 440, 0.18f, dly); if (s % 2) note(I_HAT, 69, 440, 0.12f, dly, 0.3f);
            static const int SC[5] = { 0, 3, 5, 7, 10 }; float h = hashf((int)seed, 5, 81); if (s % 4 == 0 && h < 0.7f) { int deg = (int)(hashf((int)seed, 7, 82) * 6); int nt = key + 12 + (deg >= 5 ? 12 : SC[deg]); note(I_BELL, (float)nt, BE, 0.13f, dly, -0.2f); }
        }
    }
    void sequence() {
        if (song != curSong) { curSong = song; stepN = 0; nextT = musT + 0.05; }
        double end = musT + (double)N / RATE; float sl = stepLen(); float swing = curSong == 0 ? 0.3f : curSong == 1 ? 0.12f : 0.0f;
        while (nextT < end) { float dly = (float)(nextT - musT); if (dly < 0) dly = 0; playStep(stepN, dly); stepN++; nextT = musT + dly + sl * ((stepN % 2) ? (1 + swing) : (1 - swing)); }
        musT = end;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        EnterCriticalSection(&cs); sequence(); LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) {
            sPh += 1.0f / RATE; float swell = 0.5f + 0.5f * sinf(sPh * 0.7f) * sinf(sPh * 0.29f + 1); float y = n(); s1 += (y - s1) * (0.04f + 0.08f * swell); s2 += (s1 - s2) * 0.02f; float surf = (s1 - s2) * (0.25f + 0.75f * swell * swell);
            // birds: little chirps with a fast pitch glide
            if (bird <= 0.0005f && rnd01(r) < 0.35f / RATE * birdK) { bird = 1; birdF = 2600 + 1800 * rnd01(r); }
            float chirp = 0; if (bird > 0.0005f) { bird *= 0.99965f; float f = birdF * (1 + 0.25f * sinf((1 - bird) * 90)); birdPh += f / RATE; chirp = sinf(2 * PI * birdPh) * bird * (0.5f + 0.5f * sinf((1 - bird) * 300)); }
            crT += 1.0f / RATE; if (crT > 0.85f) crT -= 0.85f; crGate = (crT < 0.18f && fmodf(crT, 0.06f) < 0.035f) ? 1.0f : 0.0f; crPh += 4300.0f / RATE; float crick = sinf(2 * PI * crPh) * crGate;
            float L = surf * 0.5f * surfK + chirp * 0.05f * birdK + crick * 0.018f * cricketK;
            float R = surf * 0.45f * surfK + chirp * 0.03f * birdK + crick * 0.025f * cricketK;
            m[i * 2] = L; m[i * 2 + 1] = R;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol, float mus) {
        ok = false; volume = vol; musicVol = mus; quit = false; birdK = surfK = cricketK = 0; musicK = 1; song = 0; curSong = -1; s1 = s2 = sPh = bird = birdF = birdPh = crPh = crT = crGate = 0; musT = nextT = 0; stepN = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void addLocked(int id, float l, float rr, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 72) voices.push_back(v); }
    void add(int id, float l, float rr, float rate, float delay) { if (!ok) return; EnterCriticalSection(&cs); addLocked(id, l, rr, rate, delay); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate, 0); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) {
        float d = len(rel), g = gain * 6.0f / (6.0f + d); if (g < 0.004f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.6f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate, 0);
    }
};

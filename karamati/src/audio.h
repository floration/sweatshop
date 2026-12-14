// audio.h - everything you hear is synthesised: sound effects at startup, the music live in the mixer thread.
// The music lives in audio_music.h. Picking things up plays notes from the tune's own key, so rolling is musical.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_POP, S_GULP, S_BOING, S_THUD, S_YELP, S_MOO, S_QUACK, S_MEOW, S_FANFARE, S_WHOOSH, S_TICK, S_PLINK, S_START, S_BABBLE, S_NEW, S_SPARKLE, S_SAD, S_DING, S_SPLAT,
    S_HONK, S_SQUISH, S_CLANG, S_BLUB, S_BEEP, S_CHEER, S_BARK, S_OINK, S_BAA, S_ROAR, S_ZAP, S_CRINKLE, S_SLURP, S_BOOP,
    S_SLIDEUP, S_SLIDEDOWN, S_TAIKO, S_GONG, S_YAY, S_WAHOO, S_COUNT };

// Chamberlin state-variable filter, used as a band-pass for vowel formants
struct SVF { float lo = 0, bp = 0; float run(float x, float fc, float q, float sr) { float f = 2 * sinf(PI * tmin(fc, sr * 0.16f) / sr); float hi = x - lo - q * bp; bp += f * hi; lo += f * bp; return bp; } };

static const float VOW[6][3] = { { 800, 1200, 2600 }, { 480, 850, 2500 }, { 340, 760, 2400 }, { 320, 2300, 3000 }, { 560, 1750, 2600 }, { 650, 1050, 2500 } };   // a o u i e "uh"

#include "audio_music.h"

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; u32 r;
    volatile float sfxVol = 1, musVol = 0.8f, roll = 0, rollPitch = 1; float rl1 = 0, rl2 = 0, crk = 0, musGain = 0;
    Music mus; volatile int wantStyle = 0; volatile u32 wantSeed = 1;
    void setStyle(int s, u32 seed = 1) { wantSeed = seed; wantStyle = s; if (!ok) mus.setStyle(s, seed); }
    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    // a little voice: sawtooth through vowel formants with a pitch curve
    template<class P, class Vw> void voice(int id, float secs, P pitch, Vw vowel, float breath) {
        SVF a, b, c; float ph = 0; make(id, secs, [&](float t) { float f = pitch(t); ph += f / RATE; ph -= floorf(ph); float saw = ph * 2 - 1 + n() * breath; float v[3]; vowel(t, v);
            float e = tmin(1.0f, t * 40) * tmin(1.0f, (secs - t) * 12); return (a.run(saw, v[0], 0.13f, (float)RATE) + b.run(saw, v[1], 0.12f, (float)RATE) * 0.7f + c.run(saw, v[2], 0.2f, (float)RATE) * 0.25f) * e; });
    }
    void synth() {
        r = 4242; float a = 0, b = 0;
        make(S_POP, 0.16f, [&](float t) { float f = 520 * (1 + 1.4f * t / 0.16f); a += f / RATE; return (sinf(2 * PI * a) + 0.25f * sinf(4 * PI * a)) * expf(-t * 22) * tmin(1.0f, t * 400); }); a = 0;
        make(S_GULP, 0.32f, [&](float t) { float f = 140 + 260 * sinf(PI * tmin(1.0f, t / 0.25f)); a += f / RATE; float sq = sinf(2 * PI * a); return (sq + 0.4f * sinf(6 * PI * a) * expf(-t * 10)) * expf(-t * 8) * tmin(1.0f, t * 300); }); a = 0;
        make(S_BOING, 0.7f, [&](float t) { float f = 150 * (1 + 0.55f * sinf(2 * PI * 13 * t) * expf(-t * 4)) * (1 + t * 0.6f); a += f / RATE; return (sinf(2 * PI * a) + 0.3f * sinf(4 * PI * a)) * expf(-t * 4.5f) * tmin(1.0f, t * 300); }); a = 0;
        make(S_THUD, 0.45f, [&](float t) { b += (n() - b) * 0.08f; float f = 60 + 60 * expf(-t * 20); a += f / RATE; return sinf(2 * PI * a) * expf(-t * 9) + b * 3 * expf(-t * 25); }); a = b = 0;
        voice(S_YELP, 0.55f, [](float t) { return 380 + 520 * sinf(PI * tmin(1.0f, t / 0.5f) * 0.6f) + 30 * sinf(t * 70); }, [](float t, float* v) { v[0] = 330; v[1] = 2300; v[2] = 3000; (void)t; }, 0.05f);
        voice(S_MOO, 0.9f, [](float t) { return 120 - 25 * t + 4 * sinf(t * 30); }, [](float t, float* v) { float k = tmin(1.0f, t * 3); v[0] = lerpf(300, 600, k); v[1] = lerpf(650, 1000, k); v[2] = 2400; }, 0.08f);
        voice(S_QUACK, 0.22f, [](float t) { return 420 - 200 * t; }, [](float t, float* v) { v[0] = 700; v[1] = 1400 + 600 * t; v[2] = 2800; }, 0.4f);
        voice(S_MEOW, 0.5f, [](float t) { return 520 + 200 * sinf(PI * t / 0.5f); }, [](float t, float* v) { float k = t / 0.5f; v[0] = k < 0.3f ? 330 : lerpf(330, 800, (k - 0.3f) * 2); v[1] = k < 0.3f ? 2300 : lerpf(2300, 1100, tmin(1.0f, (k - 0.3f) * 1.5f)); v[2] = 2900; }, 0.05f);
        { const float notes[6] = { 0, 4, 7, 12, 7, 12 }; const float at[6] = { 0, 0.09f, 0.18f, 0.27f, 0.42f, 0.5f }; float ph[6] = {};
          make(S_FANFARE, 1.4f, [&](float t) { float x = 0; for (int i = 0; i < 6; i++) { float tt = t - at[i]; if (tt < 0) continue; float f = 523.25f * powf(2, (notes[i] + 5) / 12.0f); ph[i] += f / RATE; float sq = (ph[i] - floorf(ph[i])) < 0.5f ? 0.5f : -0.5f; x += (sinf(2 * PI * ph[i]) * 0.7f + sq * 0.25f + sinf(2 * PI * ph[i] * 2.76f) * 0.25f * expf(-tt * 9)) * expf(-tt * (i == 5 ? 2.5f : 7)) * tmin(1.0f, tt * 300); } return x; }); }
        make(S_WHOOSH, 0.5f, [&](float t) { float x = n(); float f = 0.03f + 0.3f * sinf(PI * t / 0.5f); a += (x - a) * f; b += (a - b) * f; return (a - b * 0.5f) * sinf(PI * t / 0.5f); }); a = b = 0;
        make(S_TICK, 0.05f, [&](float t) { return sinf(2 * PI * 1200 * t) * expf(-t * 90); });
        make(S_PLINK, 0.3f, [&](float t) { return (sinf(2 * PI * 1568 * t) + 0.4f * sinf(2 * PI * 1568 * 2.76f * t)) * expf(-t * 14); });
        // the Mayor's voice: a short nasal "wak", resampled at random pitches
        voice(S_BABBLE, 0.11f, [](float t) { return 230 + 120 * sinf(t * 28); }, [](float t, float* v) { float k = tmin(1.0f, t * 25); v[0] = lerpf(300, 750, k); v[1] = lerpf(900, 1500, k); v[2] = 2700; }, 0.25f);
        { float ph[4] = {}; make(S_NEW, 0.9f, [&](float t) { float x = 0; static const float nn[4] = { 12, 16, 19, 24 }; for (int i = 0; i < 4; i++) { float tt = t - i * 0.06f; if (tt < 0) continue; float f = 523.25f * powf(2, (nn[i] + 5 - 12) / 12.0f); ph[i] += f / RATE; x += (sinf(2 * PI * ph[i]) + 0.4f * sinf(2 * PI * ph[i] * 2.76f) * expf(-tt * 8)) * expf(-tt * 4) * tmin(1.0f, tt * 400); } return x; }); }
        make(S_SPARKLE, 0.8f, [&](float t) { float x = 0; for (int i = 0; i < 6; i++) { float tt = t - i * 0.07f; if (tt < 0) continue; float f = 1800 + i * 330; x += sinf(2 * PI * f * tt) * expf(-tt * 9); } return x; });
        { float ph = 0; make(S_SAD, 1.6f, [&](float t) { int k = tmin(3, (int)(t / 0.35f)); float base[4] = { 0, -1, -2, -3 }; float f = 233.0f * powf(2, base[k] / 12.0f) * (1 + (k == 3 ? 0.03f * sinf(t * 35) : 0)); ph += f / RATE; float saw = (ph - floorf(ph)) * 2 - 1; float tt = t - k * 0.35f; float e = tmin(1.0f, tt * 30) * (k == 3 ? expf(-(tt) * 1.5f) : expf(-tt * 3)); a += (saw - a) * 0.12f; return a * e; }); a = 0; }
        make(S_DING, 0.6f, [&](float t) { return (sinf(2 * PI * 1318 * t) + 0.5f * sinf(2 * PI * 1975 * t)) * expf(-t * 6); });
        make(S_SPLAT, 0.25f, [&](float t) { b += (n() - b) * 0.15f; float f = 300 * expf(-t * 10); a += f / RATE; return b * expf(-t * 18) * 2 + sinf(2 * PI * a) * expf(-t * 12); }); a = b = 0;
        { float ph[3] = {}; make(S_START, 0.9f, [&](float t) { float x = 0; for (int i = 0; i < 3; i++) { float tt = t - i * 0.12f; if (tt < 0) continue; float f = 392.0f * powf(2, (i * 4 + 5) / 12.0f) ; ph[i] += f / RATE; x += sinf(2 * PI * ph[i]) * expf(-tt * 5) * tmin(1.0f, tt * 300); } return x; }); }
        // --- animal noises, clangs and squelches
        voice(S_HONK, 0.35f, [](float t) { return 330 - 60 * t + 15 * sinf(t * 60); }, [](float t, float* v) { v[0] = 650; v[1] = 1200; v[2] = 2600; (void)t; }, 0.55f);
        make(S_SQUISH, 0.3f, [&](float t) { float f = 90 + 500 * t; a += f / RATE; b += (n() - b) * 0.3f; return (sinf(2 * PI * a + sinf(2 * PI * a * 3) * 2.5f) * 0.8f + b * 0.5f) * sinf(PI * t / 0.3f) * expf(-t * 4); }); a = b = 0;
        make(S_CLANG, 0.7f, [&](float t) { static const float pr[5] = { 1, 2.32f, 3.17f, 4.6f, 5.9f }; float x = 0; for (int i = 0; i < 5; i++) x += sinf(2 * PI * 420 * pr[i] * t) * expf(-t * (5 + i * 3)) / (1 + i * 0.6f); return x * tmin(1.0f, t * 800); });
        make(S_BLUB, 0.35f, [&](float t) { float x = 0; for (int i = 0; i < 3; i++) { float tt = t - i * 0.09f; if (tt < 0) continue; float f = 300 + i * 120 + 1400 * tt; x += sinf(2 * PI * f * tt) * expf(-tt * 25); } return x; });
        make(S_BEEP, 0.3f, [&](float t) { float f = t < 0.12f ? 880 : 1320; float sq = sinf(2 * PI * f * t) > 0 ? 1.0f : -1.0f; return sq * 0.5f * (t < 0.11f || t > 0.14f ? 1.0f : 0.0f) * expf(-t * 4); });
        make(S_CHEER, 1.1f, [&](float t) { b += (n() - b) * 0.25f; a += (b - a) * 0.08f; float sw = 0; for (int i = 0; i < 6; i++) sw += sinf(2 * PI * (500 + i * 170 + 60 * sinf(t * (7 + i))) * t) * 0.05f; return ((b - a) * 1.6f + sw) * sinf(PI * tmin(1.0f, t / 1.1f)) ; }); a = b = 0;
        voice(S_BARK, 0.2f, [](float t) { return 420 - 700 * t; }, [](float t, float* v) { v[0] = 800; v[1] = 1300; v[2] = 2500; (void)t; }, 0.6f);
        voice(S_OINK, 0.32f, [](float t) { return 150 + 50 * sinf(t * 25); }, [](float t, float* v) { v[0] = 500; v[1] = 900 + 300 * t; v[2] = 2200; }, 0.7f);
        voice(S_BAA, 0.6f, [](float t) { return 300 + 40 * sinf(t * 2 * PI * 9); }, [](float t, float* v) { v[0] = 750; v[1] = 1300; v[2] = 2600; (void)t; }, 0.15f);
        voice(S_ROAR, 0.9f, [](float t) { return 95 + 40 * sinf(PI * t / 0.9f) + 12 * sinf(t * 90); }, [](float t, float* v) { v[0] = 700; v[1] = 1100; v[2] = 2400; (void)t; }, 0.9f);
        make(S_ZAP, 0.4f, [&](float t) { float f = 1800 * expf(-t * 7) + 200; a += f / RATE; return ((a - floorf(a)) < 0.5f ? 0.5f : -0.5f) * expf(-t * 5); }); a = 0;
        make(S_CRINKLE, 0.3f, [&](float t) { b *= 0.97f; if (rnd01(r) < 0.004f) b = 0.4f + rnd01(r) * 0.6f; a += (n() - a) * 0.6f; return (n() - a) * b * sinf(PI * t / 0.3f); }); a = b = 0;
        make(S_SLURP, 0.5f, [&](float t) { float f = 180 + 300 * t + 80 * sinf(t * 60); a += f / RATE; b += (n() - b) * 0.2f; return (sinf(2 * PI * a) * 0.6f + b * 0.6f) * sinf(PI * t / 0.5f); }); a = b = 0;
        make(S_BOOP, 0.18f, [&](float t) { float f = 700 - 1500 * t; a += f / RATE; return sinf(2 * PI * a) * expf(-t * 14) * tmin(1.0f, t * 500); }); a = 0;
        // --- cartoon stingers: slide whistles, a taiko drum, a gong, a crowd of kids going "yaaay", and a "wa-hoo!"
        make(S_SLIDEUP, 0.55f, [&](float t) { float f = 500 * powf(4.0f, t / 0.5f) * (1 + 0.02f * sinf(t * 40)); a += f / RATE; return (sinf(2 * PI * a) + n() * 0.04f) * tmin(1.0f, t * 60) * tmin(1.0f, (0.55f - t) * 20); }); a = 0;
        make(S_SLIDEDOWN, 0.6f, [&](float t) { float f = 1800 * powf(0.22f, t / 0.55f) * (1 + 0.02f * sinf(t * 40)); a += f / RATE; return (sinf(2 * PI * a) + n() * 0.04f) * tmin(1.0f, t * 60) * tmin(1.0f, (0.6f - t) * 20); }); a = 0;
        make(S_TAIKO, 0.7f, [&](float t) { float f = 70 + 60 * expf(-t * 18); a += f / RATE; b += (n() - b) * 0.2f; return sinf(2 * PI * a) * expf(-t * 5) + b * 2.5f * expf(-t * 40) + sinf(2 * PI * a * 2.3f) * 0.2f * expf(-t * 9); }); a = b = 0;
        make(S_GONG, 2.4f, [&](float t) { static const float pr[6] = { 1, 1.48f, 1.99f, 2.53f, 3.2f, 4.1f }; float x = 0; for (int i = 0; i < 6; i++) x += sinf(2 * PI * 110 * pr[i] * t * (1 + 0.004f * sinf(t * 3 + i))) * expf(-t * (1.2f + i * 0.5f)) / (1 + i * 0.4f) * (i ? tmin(1.0f, t * 4) : 1); return x * tmin(1.0f, t * 400); });
        { SVF f1[5], f2[5]; float ph[5] = {}; make(S_YAY, 1.2f, [&](float t) { float x = 0; for (int k = 0; k < 5; k++) { float p = (420 + k * 37) * (1 + 0.25f * tmin(1.0f, t * 3)) * (1 - 0.15f * tmax(0.0f, t - 0.7f)) * (1 + 0.02f * sinf(t * (31 + k * 7))); ph[k] += p / RATE; ph[k] -= floorf(ph[k]);
            float s = ph[k] * 2 - 1, k1 = tmin(1.0f, t * 6); x += f1[k].run(s, lerpf(400, 760, k1), 0.12f, (float)RATE) + f2[k].run(s, lerpf(2200, 1700, k1), 0.12f, (float)RATE) * 0.6f; } return x * tmin(1.0f, t * 20) * tmin(1.0f, (1.2f - t) * 3); }); }
        voice(S_WAHOO, 0.6f, [](float t) { return t < 0.18f ? 260 + 200 * t : 380 + 300 * sinf(PI * tmin(1.0f, (t - 0.18f) / 0.4f) * 0.5f); }, [](float t, float* v) { bool w = t < 0.18f; float k = w ? tmin(1.0f, t * 12) : tmin(1.0f, (t - 0.18f) * 10); v[0] = w ? lerpf(300, 750, k) : lerpf(500, 360, k); v[1] = w ? lerpf(700, 1150, k) : lerpf(1000, 800, k); v[2] = 2500; }, 0.1f);
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2];
        float mv = musVol, rl = roll, rp = rollPitch;
        { int ws = wantStyle; if (ws != mus.style || wantSeed != mus.seed) { mus.setStyle(ws, wantSeed); musGain = 0; } }
        for (int i = 0; i < N; i++) {
            musGain += (mv - musGain) * 0.0005f; float L = 0, R = 0; mus.sample(L, R); m[i * 2] = L * musGain * 0.55f; m[i * 2 + 1] = R * musGain * 0.55f;
            if (rl > 0.001f) { float x = n(); rl1 += (x - rl1) * 0.02f * rp; rl2 += (rl1 - rl2) * 0.05f; crk *= 0.993f; if (rnd01(r) < 0.0012f * rl) crk = 0.3f + rnd01(r) * 0.7f; float s = (rl1 * 0.5f + (rl1 - rl2) * 0.3f) * rl * 0.35f + n() * crk * 0.04f * rl; m[i * 2] += s; m[i * 2 + 1] += s; }
        }
        EnterCriticalSection(&cs);
        float sv = sfxVol;
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l * sv; m[i * 2 + 1] += x * v.r * sv; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i] * 0.9f; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        ok = false; quit = false; InitializeCriticalSection(&cs); synth(); mus.reset();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain, float rate = 1, float pan = 0) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; pan = clampf(pan, -1, 1); v.l = gain * sqrtf(0.5f * (1 - pan)) * 1.41f; v.r = gain * sqrtf(0.5f * (1 + pan)) * 1.41f; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};

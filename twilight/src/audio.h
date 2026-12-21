// audio.h - every sound is synthesized at startup; six moods of music are sequenced live in the mixer.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_TICK, S_JUMP, S_LAND, S_PICK, S_SHOT, S_HIT, S_HURT, S_DOOR, S_TALK, S_WIN, S_LOSE, S_SPRING, S_BREAK, S_CHECK, S_STEP, I_VIBE, I_BASS, I_BRUSH, I_KICK, I_THEREMIN, I_BOX, I_PLUCK, I_PAD, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit = false; bool ok = false; volatile float volume = .8f, musicVol = .6f, engine = -1, rain = 0; volatile int song = 0; u32 r = 12345; int cur = 0, step = 0; double musT = 0, nextT = 0; float ePh = 0, lp1 = 0, lp2 = 0, eVol = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < s.size(); i++) { s[i] = f(i / (float)RATE); pk = tmax(pk, fabsf(s[i])); } for (size_t i = 0; i < s.size(); i++) s[i] *= tmin(1.f, (s.size() - i) / 300.f) / pk; }
    static float mtof(float m) { return 440 * powf(2, (m - 69) / 12); }
    void synth() {
        float a = 0, b = 0; auto sn = [](float f, float t) { return sinf(2 * PI * f * t); };
        make(S_TICK, .03f, [&](float t) { return sn(1500, t) * expf(-t * 170); });
        a = 0; make(S_JUMP, .22f, [&](float t) { a += (220 + 900 * t) / RATE; return sinf(2 * PI * a) * expf(-t * 9); });
        a = 0; make(S_LAND, .16f, [&](float t) { a += (n() - a) * .1f; return sn(85, t) * expf(-t * 30) + a * expf(-t * 45) * 2; });
        make(S_PICK, .5f, [&](float t) { float u = t < .08f ? t : t - .08f, f = t < .08f ? 988.f : 1319.f; return (sn(f, t) + .3f * sn(f * 2, t)) * expf(-u * 7); });
        a = b = 0; make(S_SHOT, .5f, [&](float t) { a += (n() - a) * (.5f * expf(-t * 14) + .03f); b += (60 + 130 * expf(-t * 30)) / RATE; return a * expf(-t * 9) * 1.6f + sinf(2 * PI * b) * expf(-t * 13); });
        a = 0; make(S_HIT, .2f, [&](float t) { a += (n() - a) * .3f; return a * expf(-t * 30) + sn(300 - 600 * t, t) * expf(-t * 25) * .6f; });
        a = 0; make(S_HURT, .4f, [&](float t) { a += (260 - 380 * t) / RATE; float s = (a - floorf(a)) * 2 - 1; return s * expf(-t * 8); });
        a = b = 0; make(S_DOOR, 1.1f, [&](float t) { a += (70 + 25 * sinf(t * 9)) / RATE; float s = (a - floorf(a)) * 2 - 1; b += (s - b) * .08f; return b * sinf(PI * t / 1.1f); });
        make(S_TALK, .05f, [&](float t) { return sn(330, t) * sinf(PI * t / .05f); });
        make(S_WIN, 1.8f, [&](float t) { static const float M[5] = { 60, 64, 67, 71, 74 }; float s = 0; for (int k = 0; k < 5; k++) { float u = t - k * .13f; if (u > 0) s += (sn(mtof(M[k] + 12), u) + .3f * sn(mtof(M[k] + 24), u) * expf(-u * 5)) * expf(-u * 2.2f); } return s; });
        make(S_LOSE, 1.7f, [&](float t) { float s = 0; static const float M[3] = { 63, 60, 54 }; for (int k = 0; k < 3; k++) { float u = t - k * .28f; if (u > 0) s += (sn(mtof(M[k]), u) + .5f * sn(mtof(M[k]) * .5f, u)) * expf(-u * 2.4f); } return s; });
        a = 0; make(S_SPRING, .5f, [&](float t) { a += (200 + 500 * t + 60 * sinf(t * 90)) / RATE; return sinf(2 * PI * a) * expf(-t * 6); });
        a = 0; make(S_BREAK, .5f, [&](float t) { a += (n() - a) * .45f; float g = 0; for (int k = 0; k < 5; k++) { float u = t - k * .05f; if (u > 0) g += expf(-u * 40); } return a * g; });
        make(S_CHECK, .4f, [&](float t) { return (sn(660, t) + sn(990, t) * .6f) * expf(-t * 9); });
        a = 0; make(S_STEP, .09f, [&](float t) { a += (n() - a) * .12f; return a * expf(-t * 50); });
        make(I_VIBE, 2.2f, [&](float t) { return (sn(440, t) + .22f * sn(1760, t) * expf(-t * 6)) * (1 + .25f * sinf(t * 33)) * expf(-t * 1.9f) * tmin(1.f, t * 400); });
        make(I_BASS, .9f, [&](float t) { return (sn(55, t) + .5f * sn(110, t) * expf(-t * 5) + .2f * sn(165, t) * expf(-t * 9)) * expf(-t * 3.2f) * tmin(1.f, t * 250); });
        a = 0; make(I_BRUSH, .25f, [&](float t) { float x = n(); a += (x - a) * .4f; return (x - a) * expf(-t * 14) * tmin(1.f, t * 60); });
        a = 0; make(I_KICK, .3f, [&](float t) { a += (42 + 90 * expf(-t * 30)) / RATE; return sinf(2 * PI * a) * expf(-t * 11); });
        a = 0; make(I_THEREMIN, 3.f, [&](float t) { a += 440 * (1 + .012f * sinf(t * 34) * tmin(1.f, t * 2)) / RATE; return (sinf(2 * PI * a) + .12f * sinf(4 * PI * a)) * smooth(0, .35f, t) * (1 - smooth(1.7f, 3, t)); });
        make(I_BOX, 1.5f, [&](float t) { return (sn(440, t) + .5f * sn(1325, t) * expf(-t * 7) + .25f * sn(2900, t) * expf(-t * 18)) * expf(-t * 3.5f); });
        { int L = 200; std::vector<float> d(L); float p = 0; for (float& x : d) { p += (n() - p) * .6f; x = p; } int i = 0; make(I_PLUCK, 1.4f, [&](float) { int j = (i + 1) % L; float y = d[i]; d[i] = (d[i] + d[j]) * .4985f; i = j; return y; }); }
        make(I_PAD, 4.f, [&](float t) { return (sn(110, t) + sn(110.7f, t) + .5f * sn(220.4f, t) + .3f * sn(329.6f, t)) * smooth(0, 1.2f, t) * (1 - smooth(2.4f, 4, t)); });
    }
    void note(int id, float midi, float base, float g, float dly, float pan = 0) { g *= musicVol; if (g < .002f || voices.size() > 70) return; Voice v = { &snd[id], 0, mtof(midi) / base, g * sqrtf(.5f * (1 - pan)) * 1.4f, g * sqrtf(.5f * (1 + pan)) * 1.4f, (int)(dly * RATE) }; voices.push_back(v); }
    void playStep(int st, float d) {
        int bar = st / 8, s = st % 8, ph = bar % 4; float h = hashf(st, bar / 8, 91), h2 = hashf(st, 7, 17);
        if (cur == 1) { static const float OST[8] = { 64, 65, 70, 65, 64, 65, 71, 70 }; if (bar % 8 < 6) note(I_VIBE, OST[s] + (ph == 3 ? -1 : 0), 440, .13f, d, s & 1 ? .5f : -.5f); if (s == 0) { note(I_PAD, 40.f + (ph & 1), 110, .2f, d); } if (s == 4 && ph == 2) note(I_THEREMIN, 76.f + (int)(h * 3), 440, .10f, d, .2f); }
        else if (cur == 2) { static const int RT[4] = { 0, 5, -2, 7 }; static const int WK[8] = { 0, 99, 3, 99, 7, 99, 10, 99 }; int k = 50 + RT[ph]; if (WK[s] < 99) note(I_BASS, k - 14.f + WK[s], 55, .45f, d); note(I_BRUSH, 69, 440, s % 2 ? .05f : .10f, d, .2f); if (s == 3 || (s == 6 && h > .5f)) { note(I_VIBE, k + 15.f, 440, .09f, d, -.3f); note(I_VIBE, k + 22.f, 440, .08f, d, -.3f); note(I_VIBE, k + 26.f, 440, .07f, d, -.3f); } static const int BL[6] = { 0, 3, 5, 6, 7, 10 }; if (h2 < .3f) note(I_VIBE, k + 24.f + BL[(int)(h * 5.99f)], 440, .11f, d, .3f); }
        else if (cur == 3) { static const int RT[4] = { 0, 0, 3, -2 }; int k = 45 + RT[ph]; note(I_BASS, k - 12.f + (s % 2 ? 12 : 0), 55, .4f, d); if (s % 4 == 0) note(I_KICK, 69, 440, .55f, d); if (s % 4 == 2) note(I_BRUSH, 69, 440, .25f, d); static const int AR[8] = { 0, 3, 7, 12, 10, 7, 3, 7 }; note(I_PLUCK, k + 24.f + AR[s], 220, .22f, d, s & 1 ? .4f : -.4f); }
        else if (cur == 4) { if (s == 0) { note(I_PAD, 33.f + (ph == 2 ? 5 : ph == 3 ? 3 : 0), 110, .3f, d); note(I_PAD, 45.f + (ph & 1) * 7, 110, .15f, d, .4f); } static const int PN[5] = { 0, 2, 7, 9, 14 }; if (h < .2f) note(I_VIBE, 69.f + PN[(int)(h2 * 4.99f)], 440, .09f, d, h * 8 - .8f); }
        else if (cur == 5) { static const int ML[16] = { 0, 99, 7, 99, 8, 7, 5, 99, 3, 99, 5, 99, 2, 99, 99, 99 }; int m = ML[(st) % 16]; if (m < 99) note(I_BOX, 72.f + m + (bar % 8 > 5 ? -1 : 0), 440, .15f, d, .1f); if (s == 0) note(I_BOX, 48.f + (ph == 1 ? 3 : ph == 2 ? -4 : 0), 440, .13f, d, -.3f); if (s == 0 && ph == 0) note(I_PAD, 36, 110, .1f, d); }
        else if (cur == 6) { static const int RT[4] = { 0, -4, 3, -2 }; static const bool MN[4] = { true, false, false, false }; int k = 57 + RT[ph], t3 = MN[ph] ? 3 : 4; int AR[8] = { 0, 7, 12, 12 + t3, 7, 12, 12 + t3, 12 }; note(I_PLUCK, (float)k + AR[s], 220, .2f, d, -.2f); if (s == 0) note(I_BASS, k - 12.f, 55, .35f, d); static const int SC[5] = { 0, 3, 5, 7, 10 }; if (s % 2 == 0 && h < .5f) note(I_VIBE, 69.f + SC[(int)(h2 * 4.99f)], 440, .1f, d, .25f); }
    }
    void mix(short* o) {
        static float m[N * 2]; EnterCriticalSection(&cs); if (song != cur) { cur = song; step = 0; nextT = musT + .05; } double end = musT + (double)N / RATE; static const float SL[7] = { .3f, .27f, .22f, .16f, .42f, .26f, .21f };
        while (nextT < end) { float d = (float)tmax(0., nextT - musT); if (cur) playStep(step, d); step++; float sw = cur == 2 ? .25f : 0; nextT += SL[cur] * (step % 2 ? 1 + sw : 1 - sw); } musT = end;
        for (int i = 0; i < N; i++) { float x = n(); lp1 += (x - lp1) * .25f; float wet = lp1 * rain * .12f; float e = engine; eVol += ((e >= 0 ? .16f : 0) - eVol) * .0005f; ePh += (45 + tmax(0.f, e) * 130) / RATE; if (ePh > 1) ePh -= 1; float sq = (ePh * 2 - 1) + (fmodf(ePh * 2, 1) - .5f); lp2 += (sq - lp2) * .08f; m[i * 2] = wet + lp2 * eVol; m[i * 2 + 1] = wet * .9f + lp2 * eVol; }
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const auto& s = *v.s; int i = tmin(v.delay, N); v.delay -= i; bool done = false; for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float x = s[p] + (s[p + 1] - s[p]) * (float)(v.pos - p); m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs); for (int i = 0; i < N * 2; i++) { float x = m[i] * volume; x = x / (1 + fabsf(x) * .5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    static DWORD WINAPI thread(LPVOID p) { Audio* a = (Audio*)p; while (!a->quit) { WaitForSingleObject(a->ev, 50); for (int i = 0; i < BUFS && !a->quit; i++) if (a->hdr[i].dwFlags & WHDR_DONE) { a->mix(a->buf[i]); a->hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(a->dev, &a->hdr[i], sizeof(WAVEHDR)); } } return 0; }
    void init() {
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float rate) { if (!ok) return; EnterCriticalSection(&cs); if (voices.size() < 80) { Voice v = { &snd[id], 0, rate, l, rr, 0 }; voices.push_back(v); } LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) { float d = len(rel), g = gain * 6 / (6 + d); if (g < .004f) return; float pan = d > .3f ? clampf(dot(rel, right) / d, -1, 1) * .6f : 0; add(id, g * sqrtf(.5f * (1 - pan)) * 1.4f, g * sqrtf(.5f * (1 + pan)) * 1.4f, rate); }
};
static Audio A;

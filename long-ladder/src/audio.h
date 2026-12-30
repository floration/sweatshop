// audio.h - every sound is made at startup from sines and noise; the mixer runs in its own thread (waveOut). Birds sing by themselves.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
enum { S_CLICK, S_STEP, S_STEP2, S_CLONK, S_CRATE, S_SLIDE, S_SWING, S_DOWN, S_UP, S_WIN, S_MEOW, S_LAMP, S_CLOTH, S_NO, S_BIRD, S_BIRD2, S_SPLASH, S_GATE, S_PLATE, S_ICE, S_SAW, S_WELD, S_HAND, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r; float bird = 2;
    volatile float vol = 0.7f;
    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 12.0f) / pk; }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0; auto band = [&](float hi, float lo) { a += (n() - a) * hi; b += (a - b) * lo; return a - b; }; auto zero = [&]() { a = b = 0; };
        // a long piece of wood: it rings a little and the overtones don't quite fit
        auto wood = [&](float t, float f, float d) { if (t < 0) return 0.0f; static const float R[5] = { 1, 2.76f, 5.4f, 1.58f, 3.9f }, A[5] = { 1, .55f, .22f, .4f, .2f }; float s = 0; for (int i = 0; i < 5; i++) s += A[i] * sinf(T * f * R[i] * t) * expf(-t * d * (1 + i * .8f)); return s * tmin(1.0f, t * 2500); };
        auto thud = [&](float t, float f, float d) { return t < 0 ? 0.0f : sinf(T * (f * t + f * .03f * (1 - expf(-t * 40)))) * expf(-t * d) * tmin(1.0f, t * 700); };
        make(S_CLICK, .07f, [&](float t) { return wood(t, 900, 70); }); zero(); make(S_STEP, .13f, [&](float t) { return thud(t, 120, 45) + band(.45f, .08f) * .9f * expf(-t * 50); }); zero(); make(S_STEP2, .13f, [&](float t) { return thud(t, 104, 42) + band(.40f, .08f) * .8f * expf(-t * 45); });
        make(S_CLONK, .55f, [&](float t) { return wood(t, 392, 11) + .5f * wood(t - .07f, 400, 18) + .25f * wood(t - .125f, 396, 26) + .6f * thud(t, 150, 30); });
        zero(); make(S_CRATE, .32f, [&](float t) { float g = .5f + .5f * sinf(t * 210 + 3 * sinf(t * 37)); return band(.30f, .05f) * g * sinf(PI * clampf(t / .32f, 0, 1)) * 2 + .5f * thud(t, 95, 18) + .25f * wood(t - .02f, 260, 30); });
        zero(); make(S_SLIDE, .24f, [&](float t) { float s = band(.35f, .10f) * sinf(PI * clampf(t / .24f, 0, 1)) * 1.6f; return s + .8f * wood(t - .05f, 620, 45) + .8f * wood(t - .16f, 660, 45); });
        zero(); make(S_SWING, .30f, [&](float t) { float u = t / .30f; a += (n() - a) * (.05f + .16f * sinf(PI * u)); b += (a - b) * .04f; return (a - b) * sinf(PI * u) * sinf(PI * u); });
        make(S_DOWN, .5f, [&](float t) { return wood(t - .03f, 300, 14) + .9f * wood(t - .095f, 345, 15) + .7f * thud(t - .03f, 110, 22) + .3f * wood(t - .17f, 320, 26); }); make(S_UP, .30f, [&](float t) { return .7f * wood(t, 470, 26) + .6f * wood(t - .10f, 560, 28); });
        make(S_WIN, 1.9f, [&](float t) { static const float f[6] = { 392, 523.3f, 659.3f, 784, 659.3f, 1046.5f }, at[6] = { 0, .13f, .26f, .39f, .56f, .69f }; float s = 0; for (int i = 0; i < 6; i++) { float u = t - at[i]; if (u > 0) { float d = i == 5 ? 2.4f : 6; s += (sinf(T * f[i] * u) + .35f * sinf(T * f[i] * 4 * u) * expf(-u * 14) + .2f * sinf(T * f[i] * 2 * u)) * expf(-u * d) * tmin(1.0f, u * 500); } } return s; });
        { float x1 = 0, x2 = 0, ph = 0; make(S_MEOW, .62f, [&](float t) { float u = t / .62f, f = 520 + 260 * sinf(PI * powf(u, .7f)) - 130 * u, F = lerpf(900, 1900, sinf(PI * tmin(1.0f, u * 1.25f))); ph += f / RATE; ph -= floorf(ph); float s = (ph * 2 - 1) + .1f * n(), w = T * F / RATE; x1 += w * (s - x1 * .35f - x2); x2 += w * x1; return (x1 + s * .12f) * powf(sinf(PI * powf(u, .6f)), 1.2f); }); }
        make(S_LAMP, .9f, [&](float t) { return wood(t, 1400, 60) * .5f + (sinf(T * 1318.5f * t) + .5f * sinf(T * 2637 * t)) * expf(-t * 5) * tmin(1.0f, t * 60) * .8f; }); zero(); make(S_CLOTH, .5f, [&](float t) { float u = t / .5f; return band(.22f, .05f) * (.4f + .6f * fabsf(sinf(t * 46))) * sinf(PI * powf(u, .5f)) + .5f * thud(t - .38f, 170, 40); }); make(S_NO, .16f, [&](float t) { return thud(t, 170, 26) + .5f * wood(t, 240, 40); });
        // a block goes under, a gate slides in its shaft, a plate clicks down, boots on ice
        zero(); make(S_SPLASH, .85f, [&](float t) { float k = .10f + .35f * expf(-t * 7); return band(k, .03f) * expf(-t * 5) * tmin(1.0f, t * 60) * 1.7f + .8f * thud(t, 74, 13) + .22f * sinf(T * (320 + 260 * sinf(t * 31)) * t) * expf(-t * 9) * tmin(1.0f, t * 9); });
        zero(); make(S_GATE, .36f, [&](float t) { float e = sinf(PI * clampf(t / .30f, 0, 1)); return band(.18f, .04f) * e * 1.3f + .28f * e * sinf(T * (92 + 40 * t) * t) + .7f * thud(t - .25f, 84, 24) + .2f * wood(t - .25f, 240, 30); });
        make(S_PLATE, .22f, [&](float t) { return thud(t, 140, 30) + .5f * wood(t - .02f, 520, 38) + .25f * sinf(T * 1040 * t) * expf(-t * 26) * tmin(1.0f, t * 200); }); zero(); make(S_ICE, .46f, [&](float t) { float u = t / .46f; return band(.70f, .30f) * powf(1 - u, 1.3f) * tmin(1.0f, t * 40) * (1 + .4f * sinf(t * 140)) + .10f * sinf(T * (1900 - 700 * u) * t) * (1 - u); });
        // a saw bites into metal and lets go, a welder crackles, a ladder slaps into another pair of gloves
        zero(); make(S_SAW, .62f, [&](float t) { const float e = tmin(1.0f, t * 22) * smooth(.62f, .34f, t), f = 1150 - 420 * smooth(.04f, .20f, t) + 260 * smooth(.30f, .60f, t); return e * (band(.75f, .25f) * 1.1f + .34f * sinf(T * f * t + 2.2f * sinf(T * 61 * t)) + .20f * sinf(T * f * 2.03f * t)) + .5f * wood(t - .30f, 340, 20); });
        zero(); { float g = 0; make(S_WELD, .58f, [&](float t) { if (r.f() < .0035f) g = 1; g *= .9984f; const float e = smooth(.58f, .30f, t) * tmin(1.0f, t * 90); return e * (band(.85f, .30f) * (.25f + 1.6f * g) + .30f * sinf(T * 100 * t) * (sinf(T * 50 * t) > 0 ? 1.f : .3f)) + .35f * wood(t - .02f, 640, 24); }); }
        zero(); make(S_HAND, .26f, [&](float t) { return band(.32f, .07f) * expf(-t * 40) * 1.4f + .8f * wood(t - .015f, 430, 24) + .6f * wood(t - .075f, 520, 30) + .4f * thud(t, 150, 34); });
        auto chirp =[&](int id, int k, float f0, float len) { make(id, len * k + .1f, [&](float t) { int i = (int)(t / len); float u = t / len - i; if (i >= k) return 0.0f; float f = f0 * (1 + .10f * i) * (1 + .22f * sinf(PI * u)); return sinf(T * f * t + 6 * sinf(PI * u)) * powf(sinf(PI * u), 2); }); }; chirp(S_BIRD, 4, 2900, .11f); chirp(S_BIRD2, 6, 3700, .07f);
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mix(short* o) {
        static float m[N * 2]; memset(m, 0, sizeof m); EnterCriticalSection(&cs); bird -= N / (float)RATE; if (bird < 0) { bird = r.f(2.5f, 9); float g = r.f(.012f, .035f), p = r.f(-.8f, .8f); Voice v = { &snd[r.f() < .6f ? S_BIRD : S_BIRD2], 0, r.f(.85f, 1.15f), g * (1 - tmax(0.0f, p)), g * (1 + tmin(0.0f, p)) }; voices.push_back(v); }
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * vol; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * .4f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); r.s = 4242; synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = .5f, float rate = 1, float pan = 0) { if (!ok || id < 0 || gain < .004f) return; Voice v = { &snd[id], 0, rate, gain * (1 - tmax(0.0f, pan)), gain * (1 + tmin(0.0f, pan)) }; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};

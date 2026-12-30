// sound.h - a few made-up sounds and the surf, through waveOut on its own thread
#pragma once
#include "base.h"
#include <mmsystem.h>
#include <atomic>
enum { S_DIG, S_CHOP, S_COIN, S_POUR, S_BUY, S_NO, S_ENGINE, S_BOOM, S_ROCK, S_CLANG, S_HISS };
struct Sound {
    struct Voice { int kind; float t, vol, lp; }; Voice v[24] = {}; CRITICAL_SECTION cs; HWAVEOUT out = 0; HANDLE th = 0, ev = 0; std::atomic<bool> stop{ false }; std::atomic<float> volume{ .7f };
    static float length(int k) { static const float L[] = { .22f, .25f, .3f, .25f, .5f, .2f, .5f, 2.6f, .3f, .35f, .3f }; return L[k]; }
    void play(int k, float vol = 1) { if (!out) return; EnterCriticalSection(&cs); int b = 0; for (int i = 0; i < 24; i++) { if (v[i].vol <= 0) { b = i; break; } if (v[i].t > v[b].t) b = i; } v[b] = { k, 0, vol, 0 }; LeaveCriticalSection(&cs); }
    void init() { InitializeCriticalSection(&cs); ev = CreateEventA(0, 0, 0, 0); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = 44100; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = 88200; if (waveOutOpen(&out, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT)) { out = 0; return; } th = CreateThread(0, 0, run, this, 0, 0); }
    void shutdown() { stop = true; if (th) { SetEvent(ev); WaitForSingleObject(th, 1000); } if (out) { waveOutReset(out); waveOutClose(out); } }
    static DWORD WINAPI run(void* p) { ((Sound*)p)->loop(); return 0; }
    void loop() {
        static short buf[4][1024]; static WAVEHDR h[4]; for (int i = 0; i < 4; i++) { h[i].lpData = (char*)buf[i]; h[i].dwBufferLength = 2048; waveOutPrepareHeader(out, &h[i], sizeof(WAVEHDR)); h[i].dwFlags |= WHDR_DONE; } u32 s = 77; float surf = 0; double T = 0;
        while (!stop) { bool any = false; for (int i = 0; i < 4; i++) if (h[i].dwFlags & WHDR_DONE) { fill(buf[i], s, surf, T); h[i].dwFlags &= ~WHDR_DONE; waveOutWrite(out, &h[i], sizeof(WAVEHDR)); any = true; } if (!any) WaitForSingleObject(ev, 50); }
    }
    void fill(short* o, u32& s, float& surf, double& T) {
        const float dt = 1 / 44100.f; EnterCriticalSection(&cs);
        for (int i = 0; i < 1024; i++) {
            float n = rnd01(s) * 2 - 1, x = 0; T += dt; surf += (n - surf) * .05f; x += surf * (.10f + .09f * (float)sin(T * .7) + .04f * (float)sin(T * .31));
            for (Voice& a : v) if (a.vol > 0) {
                float t = a.t, y = 0, L = length(a.kind), e = 1 - t / L;
                switch (a.kind) {
                case S_DIG: a.lp += (n - a.lp) * (.12f + .2f * e); y = a.lp * e * e * 1.3f; break; case S_CHOP: y = sinf(t * 1100 * (1 - t)) * expf(-t * 30) * .7f + n * expf(-t * 60) * .4f; break;
                case S_COIN: y = sinf(t * 6283 * (t < .07f ? 1.05f : 1.57f)) * e * e * .25f; break; case S_POUR: a.lp += (n - a.lp) * .06f; y = a.lp * e * .9f; break;
                case S_BUY: { float f = t < .1f ? 523.f : t < .2f ? 659.f : 784.f; y = sinf(t * f * 6.283f) * e * .25f; } break; case S_NO: y = (sinf(t * 900) > 0 ? .1f : -.1f) * e; break;
                case S_ENGINE: a.lp += (((sinf(t * 330) > 0 ? .6f : -.6f) + n * .5f) - a.lp) * .06f; y = a.lp * e * .6f; break; case S_BOOM: a.lp += (n - a.lp) * (.012f + .25f * expf(-t * 9)); y = (a.lp * 5 * expf(-t * 1.8f) + sinf(260 * (1 - expf(-t * 3))) * expf(-t * 3.2f) * .9f + n * expf(-t * 40) * .6f) * tmin(1.f, t * 900); break; case S_ROCK: a.lp += (n - a.lp) * .12f; y = (a.lp * 1.6f + sinf(t * 500 * (1 - t)) * .5f) * expf(-t * 17); break; case S_CLANG: y = (sinf(t * 11000) + sinf(t * 16700) * .6f + sinf(t * 7100) * .5f) * expf(-t * 14) * .16f; break; case S_HISS: y = n * e * e * .12f; break; }
                x += y * a.vol; a.t += dt; if (a.t >= L) a.vol = 0;
            }
            o[i] = (short)(clampf(x * volume, -1, 1) * 30000);
        }
        LeaveCriticalSection(&cs);
    }
};

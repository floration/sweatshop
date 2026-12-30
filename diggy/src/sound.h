// sound.h - everything you hear is computed: the surf, a diesel that labors under load, hydraulics, a chainsaw, and short noises. Through waveOut on its own thread
#pragma once
#include "base.h"
#include <mmsystem.h>
#include <atomic>
enum { S_STAB, S_CHOP, S_COIN, S_POUR, S_BUY, S_NO, S_THUD, S_BOOM, S_ROCK, S_CLANG, S_HISS, S_SQUELCH, S_LIFT, S_STEP, S_CREAK, S_BEEP, S_JACK, NSOUND };
struct Sound {
    struct Voice { int kind; float t, vol, lp, lp2, pitch; }; Voice v[28] = {}; CRITICAL_SECTION cs; HWAVEOUT out = 0; HANDLE th = 0, ev = 0; std::atomic<bool> stop{ false }; std::atomic<float> volume{ .7f };
    std::atomic<float> engine{ 0 }, load{ 0 }, hydro{ 0 }, size{ 1 }, saw{ 0 }, flow{ 0 };      // engine: how loud, load: how hard it works 0..1, hydro: how fast the arm moves, size of the machine, flow: dirt running
    float e_ = 0, l_ = 0, h_ = 0, w_ = 0, f_ = 0, ph = 0, hph = 0, sph = 0, elp = 0, elp2 = 0, flp = 0;
    static float length(int k) { static const float L[NSOUND] = { .34f, .25f, .3f, .3f, .5f, .2f, .4f, 2.8f, .3f, .4f, .3f, .4f, .32f, .13f, .5f, .12f, .09f }; return L[k]; }
    void play(int k, float vol = 1, float pitch = 1) { if (!out || vol <= 0) return; EnterCriticalSection(&cs); int b = 0; for (int i = 0; i < 28; i++) { if (v[i].vol <= 0) { b = i; break; } if (v[i].t > v[b].t) b = i; } v[b] = { k, 0, vol, 0, 0, pitch * rnd(.93f, 1.07f) }; LeaveCriticalSection(&cs); }
    void init() { InitializeCriticalSection(&cs); ev = CreateEventA(0, 0, 0, 0); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = 44100; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = 88200; if (waveOutOpen(&out, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT)) { out = 0; return; } th = CreateThread(0, 0, run, this, 0, 0); }
    void shutdown() { stop = true; if (th) { SetEvent(ev); WaitForSingleObject(th, 1000); } if (out) { waveOutReset(out); waveOutClose(out); } }
    static DWORD WINAPI run(void* p) { ((Sound*)p)->loop(); return 0; }
    void loop() {
        static short buf[4][1024]; static WAVEHDR h[4]; for (int i = 0; i < 4; i++) { h[i].lpData = (char*)buf[i]; h[i].dwBufferLength = 2048; waveOutPrepareHeader(out, &h[i], sizeof(WAVEHDR)); h[i].dwFlags |= WHDR_DONE; } u32 s = 77; float surf = 0; double T = 0;
        while (!stop) { bool any = false; for (int i = 0; i < 4; i++) if (h[i].dwFlags & WHDR_DONE) { fill(buf[i], s, surf, T); h[i].dwFlags &= ~WHDR_DONE; waveOutWrite(out, &h[i], sizeof(WAVEHDR)); any = true; } if (!any) WaitForSingleObject(ev, 50); }
    }
    void fill(short* o, u32& s, float& surf, double& T) {
        const float dt = 1 / 44100.f, TAU = 6.2831853f; EnterCriticalSection(&cs); const float eg = engine, lg = load, hg = hydro, wg = saw, fg = flow, sz = size;
        for (int i = 0; i < 1024; i++) {
            float n = rnd01(s) * 2 - 1, x = 0; T += dt; surf += (n - surf) * .05f; x += surf * (.09f + .08f * (float)sin(T * .7) + .04f * (float)sin(T * .31)); const float k = .0004f; e_ += (eg - e_) * k; l_ += (lg - l_) * k; h_ += (hg - h_) * k; w_ += (wg - w_) * k; f_ += (fg - f_) * k * 2;
            if (e_ > .001f) {      // cylinders firing: it speeds up when asked for power and bogs down when that is too much
                float hz = (27 + 17 * tmin(1.f, h_ + .3f * l_) - 9 * l_ * l_) / powf(sz, .33f); ph += hz * dt; if (ph >= 1) ph -= 1; float beat = expf(-ph * 7), half = ph * 2 >= 1 ? ph * 2 - 1 : ph * 2; elp += ((n * (.35f + .6f * l_) + (ph < .5f ? .5f : -.5f)) * beat + .35f * expf(-half * 9) - elp) * (.05f + .07f * l_); elp2 += (elp - elp2) * .3f; x += elp2 * e_ * (1.0f + .9f * l_); hph += (230 + 420 * h_ - 110 * l_) * dt / powf(sz, .2f); if (hph >= 1) hph -= 1; x += (sinf(hph * TAU) * .5f + sinf(hph * TAU * 2) * .25f) * h_ * e_ * .055f; }
            if (w_ > .001f) { sph += (95 + 60 * w_) * dt; if (sph >= 1) sph -= 1; x += ((sph < .3f ? .5f : -.2f) + n * .25f) * w_ * .16f; } if (f_ > .001f) { flp += (n - flp) * .11f; x += flp * f_ * .8f; }
            for (Voice& a : v) if (a.vol > 0) {
                float t = a.t, y = 0, L = length(a.kind), e = 1 - t / L, p = a.pitch;
                switch (a.kind) {
                case S_STAB: a.lp += (n - a.lp) * (.10f + .35f * expf(-t * 22)) * p; y = a.lp * (expf(-t * 12) * 1.5f + .25f * e) * tmin(1.f, t * 300); break; case S_CHOP: y = sinf(t * 1100 * p * (1 - t)) * expf(-t * 30) * .7f + n * expf(-t * 60) * .4f; break;
                case S_COIN: y = sinf(t * 6283 * (t < .07f ? 1.05f : 1.57f)) * e * e * .2f; break; case S_POUR: a.lp += (n - a.lp) * .09f * p; y = a.lp * e * tmin(1.f, t * 30) * .9f; break; case S_BUY: { float f = t < .1f ? 523.f : t < .2f ? 659.f : 784.f; y = sinf(t * f * TAU) * e * .22f; } break; case S_NO: y = (sinf(t * 900) > 0 ? .08f : -.08f) * e; break;
                case S_THUD: a.lp += (n - a.lp) * .05f * p; y = sinf(75 * p * (1 - expf(-t * 9))) * expf(-t * 13) * 1.0f + a.lp * expf(-t * 11) * 1.8f; break; case S_BOOM: a.lp += (n - a.lp) * (.012f + .25f * expf(-t * 9)); y = (a.lp * 5 * expf(-t * 1.8f) + sinf(260 * (1 - expf(-t * 3))) * expf(-t * 3.2f) * .9f + n * expf(-t * 40) * .6f) * tmin(1.f, t * 900); break;
                case S_ROCK: a.lp += (n - a.lp) * .16f * p; y = (a.lp * 1.6f + sinf(t * 700 * p * (1 - t)) * .4f + sinf(t * 1730 * p) * expf(-t * 40) * .3f) * expf(-t * 19); break; case S_CLANG: y = (sinf(t * 9200 * p) + sinf(t * 14900 * p) * .7f + sinf(t * 5300 * p) * .8f + sinf(t * 21100 * p) * .3f) * expf(-t * 12) * .15f + n * expf(-t * 90) * .5f; break; case S_HISS: y = n * e * e * .12f; break;
                case S_SQUELCH: { a.lp += (n - a.lp) * .22f; a.lp2 += (a.lp - a.lp2) * (.03f + .10f * fabsf(sinf(t * 60 * p + 6 * t * t))); y = a.lp2 * 3.2f * e * tmin(1.f, t * 25); } break; case S_LIFT: a.lp += (n - a.lp) * (.05f + .12f * t / L); y = a.lp * sinf(PI * t / L) * 1.3f; break; case S_STEP: a.lp += (n - a.lp) * .10f * p; y = a.lp * e * e * 1.1f; break;
                case S_CREAK: { float f = 180 + 60 * sinf(t * 23 * p); a.lp2 += f * p * dt; if (a.lp2 > 1) a.lp2 -= 1; a.lp += ((a.lp2 < .12f ? 1.f : -.1f) - a.lp) * .12f; y = a.lp * sinf(PI * t / L) * .22f; } break; case S_BEEP: y = (sinf(t * 1900 * TAU) > 0 ? .06f : -.06f) * (e > .1f); break; case S_JACK: a.lp += (n - a.lp) * .3f; y = (a.lp + sinf(t * 5100 * p) * .3f + sinf(t * 420) * .7f) * expf(-t * 45) * .8f; break; }
                x += y * a.vol; a.t += dt; if (a.t >= L) a.vol = 0;
            }
            x *= volume; o[i] = (short)(x / (1 + fabsf(x) * .35f) * 27000 > 32000 ? 32000 : x / (1 + fabsf(x) * .35f) * 27000 < -32000 ? -32000 : x / (1 + fabsf(x) * .35f) * 27000);
        }
        LeaveCriticalSection(&cs);
    }
};

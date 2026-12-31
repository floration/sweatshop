// snd.h - the clack of dice, synthesized. A small thread keeps waveOut fed.
#pragma once
#include "base.h"
#include <mmsystem.h>
#include <mutex>

struct Voice { float t = 0, f = 0, amp = 0, pan = 0, dull = 0, ring = 1; };
static struct Snd {
    std::mutex m; std::vector<Voice> v; HWAVEOUT h = 0; bool on = true; std::atomic<bool> stop{ false }; std::thread th;
    void clack(float power, float x, float size, float pitch, float ring, float dull) {   /* pitch: 1 is resin; ring: how long it sings; dull: how much of it is a thud */ if (!on || !h) return; std::lock_guard<std::mutex> l(m); if (v.size() > 14) return; Voice a; a.f = (2500 - 900 * dull) * pitch / size * (.85f + .3f * (rand() % 100) / 100.f); a.amp = std::min(.34f, power * .014f); a.pan = clampf(x / 8, -.8f, .8f); a.dull = .4f + .8f * dull; a.ring = ring; v.push_back(a); }
    void run() {
        const int N = 512, B = 4; static short buf[B][N * 2]; WAVEHDR hd[B] = {}; for (int i = 0; i < B; i++) { hd[i].lpData = (LPSTR)buf[i]; hd[i].dwBufferLength = N * 4; waveOutPrepareHeader(h, &hd[i], sizeof(WAVEHDR)); hd[i].dwFlags |= WHDR_DONE; } u32 ns = 1;
        while (!stop) { bool any = false; for (int i = 0; i < B; i++) { if (!(hd[i].dwFlags & WHDR_DONE)) continue; any = true; static float mix[N * 2]; memset(mix, 0, sizeof mix); { std::lock_guard<std::mutex> l(m); for (auto& a : v) for (int k = 0; k < N; k++) { float t = a.t; a.t += 1 / 44100.f; ns = ns * 1664525u + 1013904223u; float nz = (int)ns / 2147483648.f; const float u = t / a.ring; float s = sinf(6.2832f * a.f * t) * expf(-u * 90) + .6f * sinf(6.2832f * a.f * 1.83f * t) * expf(-u * 140) + .35f * sinf(6.2832f * a.f * 2.71f * t) * expf(-u * 210) + nz * (1.1f - .7f * a.dull) * expf(-t * 700) + a.dull * .9f * sinf(6.2832f * 170 * t) * expf(-t * 45); s *= a.amp * std::min(1.f, t * 4000); mix[k * 2] += s * (1 - a.pan); mix[k * 2 + 1] += s * (1 + a.pan); } v.erase(std::remove_if(v.begin(), v.end(), [](const Voice& a) { return a.t > .2f && a.t > .07f * a.ring; }), v.end()); }
            for (int k = 0; k < N * 2; k++) buf[i][k] = (short)(tanhf(mix[k]) * 30000); hd[i].dwFlags &= ~WHDR_DONE; waveOutWrite(h, &hd[i], sizeof(WAVEHDR)); } if (!any) Sleep(3); }
        waveOutReset(h); waveOutClose(h);
    }
    void start() { WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = 44100; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = 176400; if (waveOutOpen(&h, WAVE_MAPPER, &f, 0, 0, 0) != MMSYSERR_NOERROR) { h = 0; return; } th = std::thread([this] { run(); }); }
    void end() { stop = true; if (th.joinable()) th.join(); }
} S;

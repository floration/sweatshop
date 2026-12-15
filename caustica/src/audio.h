// audio.h - tiny waveOut synth: struck-glass bells (inharmonic partials), filtered noise for splashes and flames,
// water plips, and a slow two-note drone under everything. All generated, no samples.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
#include <thread>
#include <mutex>
#include <atomic>

struct Audio {
    enum { BELL, NOISE, PLIP, CLICK };
    struct Voice { int type; float f, t, dur, amp, pan, lp, ph[4]; };
    static const int RATE = 44100, FRAMES = 1024, NB = 4;
    HWAVEOUT wo = 0; WAVEHDR hdr[NB]; short buf[NB][FRAMES * 2]; std::thread th; std::mutex mu; std::vector<Voice> voices; std::atomic<bool> run{ false };
    float droneT = 0, droneVol = 0.0f, droneTarget = 1.0f, master = 0.7f; u32 nz = 12345;

    void init() {
        WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = RATE; wf.wBitsPerSample = 16; wf.nBlockAlign = 4; wf.nAvgBytesPerSec = RATE * 4;
        if (waveOutOpen(&wo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { wo = 0; return; }
        for (int i = 0; i < NB; i++) { memset(&hdr[i], 0, sizeof hdr[i]); hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader(wo, &hdr[i], sizeof hdr[i]); hdr[i].dwFlags |= WHDR_DONE; }
        run = true; th = std::thread([this] { loop(); });
    }
    void shutdown() { if (!wo) return; run = false; th.join(); waveOutReset(wo); for (int i = 0; i < NB; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo); wo = 0; }
    void loop() {
        while (run) {
            for (int i = 0; i < NB; i++) if (hdr[i].dwFlags & WHDR_DONE) { render(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(wo, &hdr[i], sizeof hdr[i]); }
            Sleep(4);
        }
    }
    void add(int type, float f, float dur, float amp, float pan = 0) {
        if (!wo) return; std::lock_guard<std::mutex> l(mu); if (voices.size() > 40) voices.erase(voices.begin());
        Voice v = {}; v.type = type; v.f = f; v.dur = dur; v.amp = amp; v.pan = clampf(pan, -1, 1); voices.push_back(v);
    }
    // a struck glass: 4 inharmonic partials, the high ones die first
    void bell(float f, float amp = 0.25f, float pan = 0) { add(BELL, f, 2.6f, amp, pan); }
    void noise(float cutoff, float dur, float amp, float pan = 0) { add(NOISE, cutoff, dur, amp, pan); }
    void plip(float f, float amp = 0.18f, float pan = 0) { add(PLIP, f, 0.22f, amp, pan); }
    void click(float f = 1800, float amp = 0.08f) { add(CLICK, f, 0.05f, amp, 0); }

    void render(short* out) {
        static float L[FRAMES], R[FRAMES]; memset(L, 0, sizeof L); memset(R, 0, sizeof R); const float dt = 1.0f / RATE;
        // drone: A1 + E2 with slow beating, very quiet
        for (int i = 0; i < FRAMES; i++) {
            droneVol += (droneTarget - droneVol) * 0.00002f; droneT += dt; float t = droneT;
            float s = sinf(2 * PI * 55.0f * t) * 0.5f + sinf(2 * PI * 55.3f * t) * 0.5f + sinf(2 * PI * 82.4f * t + sinf(t * 0.3f) * 2) * 0.35f + sinf(2 * PI * 164.8f * t) * 0.08f * (0.5f + 0.5f * sinf(t * 0.21f));
            s *= 0.035f * droneVol; L[i] += s; R[i] += s;
        }
        {
            std::lock_guard<std::mutex> l(mu);
            for (auto& v : voices) {
                float gl = sqrtf(0.5f * (1 - v.pan)), gr = sqrtf(0.5f * (1 + v.pan));
                for (int i = 0; i < FRAMES && v.t < v.dur; i++, v.t += dt) {
                    float s = 0, t = v.t;
                    if (v.type == BELL) {
                        static const float mul[4] = { 1.0f, 2.76f, 5.40f, 8.93f }, dec[4] = { 1.6f, 3.2f, 6.0f, 11.0f }, w[4] = { 1.0f, 0.5f, 0.28f, 0.16f };
                        for (int k = 0; k < 4; k++) { v.ph[k] += 2 * PI * v.f * mul[k] * dt; s += sinf(v.ph[k]) * w[k] * expf(-t * dec[k]); }
                        s *= tmin(1.0f, t * 400.0f);
                    } else if (v.type == NOISE) {
                        nz ^= nz << 13; nz ^= nz >> 17; nz ^= nz << 5; float n = (nz >> 8) * (1.0f / 8388608.0f) - 1.0f; float a = clampf(v.f * dt * 6.28f, 0, 1); v.lp += (n - v.lp) * a;
                        float env = sinf(PI * clampf(t / v.dur, 0, 1)); s = v.lp * env * 1.6f;
                    } else if (v.type == PLIP) { float f = v.f * (1.0f + 1.5f * expf(-t * 30)); v.ph[0] += 2 * PI * f * dt; s = sinf(v.ph[0]) * expf(-t * 18); }
                    else { v.ph[0] += 2 * PI * v.f * dt; s = sinf(v.ph[0]) * expf(-t * 90); }
                    s *= v.amp; L[i] += s * gl; R[i] += s * gr;
                }
            }
            voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& v) { return v.t >= v.dur; }), voices.end());
        }
        for (int i = 0; i < FRAMES; i++) { float l = tanhf(L[i] * master), r = tanhf(R[i] * master); out[i * 2] = (short)(l * 32000); out[i * 2 + 1] = (short)(r * 32000); }
    }
};

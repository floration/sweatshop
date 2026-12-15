// audio.h - tiny waveOut synth: shutter clicks, UI ticks, the till, crickets at the dark site.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
#include <mutex>
#include <thread>
#include <atomic>

struct Voice { int type; float t, dur, f, vol; u32 seed; };
enum Sfx { SFX_CLICK, SFX_SHUTTER, SFX_CASH, SFX_BUZZ, SFX_CHIRP, SFX_DONE, SFX_SAT };

struct Audio {
    HWAVEOUT wo = 0; static const int RATE = 44100, BUF = 1024, NBUF = 4;
    short bufs[NBUF][BUF * 2]; WAVEHDR hdr[NBUF];
    std::mutex mx; std::vector<Voice> voices; std::thread th; std::atomic<bool> run{ false };
    float ambience = 0; float master = 0.6f; u32 rs = 12345;

    void play(int type, float vol = 1, float f = 0) {
        std::lock_guard<std::mutex> l(mx);
        Voice v; v.type = type; v.t = 0; v.vol = vol; v.f = f; v.seed = rs = rs * 1664525u + 1013904223u;
        v.dur = type == SFX_CLICK ? 0.03f : type == SFX_SHUTTER ? 0.16f : type == SFX_CASH ? 0.5f : type == SFX_BUZZ ? 0.25f : type == SFX_CHIRP ? 0.12f : type == SFX_SAT ? 0.4f : 0.6f;
        if (voices.size() < 24) voices.push_back(v);
    }
    float sample(Voice& v) {
        float t = v.t, e;
        switch (v.type) {
        case SFX_CLICK: e = expf(-t * 160); return sinf(t * 2 * PI * 1900) * e * 0.25f;
        case SFX_SHUTTER: {
            float n = ((v.seed = v.seed * 1664525u + 1013904223u) >> 9) * (2.0f / 8388608.0f) - 1;
            float a = expf(-t * 90) + (t > 0.09f ? expf(-(t - 0.09f) * 120) * 0.8f : 0);
            return n * a * 0.35f;
        }
        case SFX_CASH: { float f = t < 0.12f ? 1318 : 1760; e = expf(-fmodf(t, 0.12f) * 18) * (t < 0.45f); return (sinf(t * 2 * PI * f) + 0.4f * sinf(t * 2 * PI * f * 2.01f)) * e * 0.18f; }
        case SFX_BUZZ: e = 1 - t / v.dur; return (fmodf(t * 110, 1.0f) < 0.5f ? 0.12f : -0.12f) * e;
        case SFX_CHIRP: { float f = 4200 + 300 * sinf(t * 40); e = sinf(PI * t / v.dur) * (fmodf(t * 60, 1.0f) < 0.6f); return sinf(t * 2 * PI * f) * e * 0.035f; }
        case SFX_SAT: { e = sinf(PI * t / v.dur); return sinf(t * 2 * PI * (900 - t * 600)) * e * 0.06f; }
        default: { float f = 660 * (t < 0.15f ? 1 : t < 0.3f ? 1.25f : 1.5f); e = expf(-fmodf(t, 0.15f) * 12); return sinf(t * 2 * PI * f) * e * 0.14f; }
        }
    }
    void fill(short* out) {
        std::lock_guard<std::mutex> l(mx);
        for (int i = 0; i < BUF; i++) {
            float s = 0;
            for (auto& v : voices) { s += sample(v) * v.vol; v.t += 1.0f / RATE; }
            if (ambience > 0) {
                rs = rs * 1664525u + 1013904223u;
                if ((rs >> 8) % 90000 < (u32)(ambience * 3)) { Voice c; c.type = SFX_CHIRP; c.t = 0; c.dur = 0.12f; c.vol = ambience; c.f = 0; c.seed = rs; if (voices.size() < 24) voices.push_back(c); }
            }
            s = tanhf(s * master * 1.5f);
            short v = (short)(s * 30000); out[i * 2] = v; out[i * 2 + 1] = v;
        }
        voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& v) { return v.t > v.dur; }), voices.end());
    }
    void start() {
        WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = RATE; wf.wBitsPerSample = 16; wf.nBlockAlign = 4; wf.nAvgBytesPerSec = RATE * 4;
        if (waveOutOpen(&wo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { wo = 0; return; }
        for (int i = 0; i < NBUF; i++) { memset(&hdr[i], 0, sizeof hdr[i]); hdr[i].lpData = (LPSTR)bufs[i]; hdr[i].dwBufferLength = BUF * 4; fill(bufs[i]); waveOutPrepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutWrite(wo, &hdr[i], sizeof hdr[i]); }
        run = true;
        th = std::thread([this] {
            while (run) {
                for (int i = 0; i < NBUF; i++) if (hdr[i].dwFlags & WHDR_DONE) { fill(bufs[i]); waveOutWrite(wo, &hdr[i], sizeof hdr[i]); }
                Sleep(4);
            }
        });
    }
    void stop() { if (!wo) return; run = false; if (th.joinable()) th.join(); waveOutReset(wo); for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo); wo = 0; }
};
static Audio g_audio;
static inline void sfx(int t, float v = 1) { g_audio.play(t, v); }

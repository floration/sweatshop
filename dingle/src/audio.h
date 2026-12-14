// audio.h - waveOut synth: wind bed, stream, and a handful of one-shot foley sounds. No music, no stingers.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Sfx { SFX_STEP, SFX_CLICK, SFX_PENCIL, SFX_PAGE, SFX_THUD, SFX_DOOR, SFX_BREATH, SFX_COUNT };

struct Audio {
    static const int RATE = 44100, BUF = 1024, NBUF = 4;
    HWAVEOUT wo = 0; WAVEHDR hdr[NBUF]; short data[NBUF][BUF * 2];
    HANDLE thread = 0, ev = 0; volatile bool quit = false;
    CRITICAL_SECTION cs;
    // targets set by the game
    volatile float windVol = 0.5f, streamVol = 0, streamPan = 0, master = 1, windGust = 0; volatile bool cut = false;
    struct Voice { int type; float t, vol, pan, pitch; uint32_t seed; };
    std::vector<Voice> voices, pending;
    // filter state
    float wl1 = 0, wl2 = 0, wr1 = 0, wr2 = 0, sl = 0, sbl = 0, sr_ = 0, sbr = 0, wv = 0, sv = 0, gustPh = 0;
    uint32_t ns = 22222;
    float nz() { ns ^= ns << 13; ns ^= ns >> 17; ns ^= ns << 5; return (ns & 0xffff) / 32768.0f - 1.0f; }

    void play(Sfx s, float vol = 1, float pan = 0, float pitch = 1) {
        EnterCriticalSection(&cs); Voice v = { s, 0, vol, pan, pitch, rnd() | 1 }; pending.push_back(v); LeaveCriticalSection(&cs);
    }
    static DWORD WINAPI threadMain(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void init() {
        InitializeCriticalSection(&cs);
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&wo, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { wo = 0; return; }
        for (int i = 0; i < NBUF; i++) {
            memset(&hdr[i], 0, sizeof hdr[i]); memset(data[i], 0, sizeof data[i]);
            hdr[i].lpData = (LPSTR)data[i]; hdr[i].dwBufferLength = sizeof data[i];
            waveOutPrepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutWrite(wo, &hdr[i], sizeof hdr[i]);
        }
        thread = CreateThread(0, 0, threadMain, this, 0, 0);
    }
    void shutdown() {
        if (!wo) return; quit = true; SetEvent(ev); WaitForSingleObject(thread, 1000);
        waveOutReset(wo); for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof hdr[i]); waveOutClose(wo);
    }
    // one-shot synthesis; returns false when finished
    bool voice(Voice& v, float& l, float& r) {
        float dt = 1.0f / RATE, s = 0, t = v.t; bool alive = true;
        uint32_t& z = v.seed; z ^= z << 13; z ^= z >> 17; z ^= z << 5; float n = (z & 0xffff) / 32768.0f - 1.0f;
        switch (v.type) {
        case SFX_STEP: { // frosted grass crunch: two short filtered bursts
            float e = expf(-t * 38) + 0.6f * expf(-fmaxf(0, t - 0.045f) * 30) * (t > 0.045f);
            s = n * e * 0.33f * (0.6f + 0.4f * sinf(t * 900 * v.pitch)); alive = t < 0.22f; break; }
        case SFX_CLICK: { // brass detent of the theodolite
            s = (sinf(t * 2 * PI * 2400 * v.pitch) * expf(-t * 160) + n * expf(-t * 400) * 0.5f) * 0.5f; alive = t < 0.08f; break; }
        case SFX_PENCIL: { // graphite on paper: bursts of bright noise, a few strokes
            float ph = fmodf(t * 7.3f, 1.0f); float stroke = ph < 0.7f ? sinf(ph / 0.7f * PI) : 0;
            s = n * stroke * 0.12f * (0.7f + 0.3f * sinf(t * 53)); alive = t < 0.9f; break; }
        case SFX_PAGE: { float e = sinf(clampf(t / 0.28f, 0, 1) * PI); s = n * e * 0.16f; alive = t < 0.28f; break; }
        case SFX_THUD: { s = (sinf(t * 2 * PI * 90) * expf(-t * 25) * 0.6f + n * expf(-t * 60) * 0.3f); alive = t < 0.3f; break; }
        case SFX_DOOR: { s = (sinf(t * 2 * PI * (180 + 60 * sinf(t * 9))) * 0.12f * sinf(clampf(t / 0.6f, 0, 1) * PI) + n * expf(-fmaxf(0, t - 0.55f) * 30) * 0.4f * (t > 0.55f)); alive = t < 0.8f; break; }
        case SFX_BREATH: { float e = sinf(clampf(t / 1.4f, 0, 1) * PI); s = n * e * e * 0.05f; alive = t < 1.4f; break; }
        }
        s *= v.vol; l = s * (1 - fmaxf(0, v.pan)); r = s * (1 + fminf(0, v.pan));
        v.t += dt; return alive;
    }
    void run() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
        while (!quit) {
            WaitForSingleObject(ev, 50);
            for (int b = 0; b < NBUF; b++) {
                if (!(hdr[b].dwFlags & WHDR_DONE)) continue;
                EnterCriticalSection(&cs); for (auto& p : pending) voices.push_back(p); pending.clear(); LeaveCriticalSection(&cs);
                short* o = data[b];
                for (int i = 0; i < BUF; i++) {
                    // wind: two decorrelated lowpassed noises with slow gusts
                    if (cut) { wv = 0; sv = 0; cut = false; }   // silence lands on one sample, not a fade
                    wv += (windVol - wv) * 0.00005f; sv += (streamVol - sv) * 0.0001f;
                    gustPh += 1.0f / RATE;
                    float gust = 0.55f + 0.3f * sinf(gustPh * 0.37f) + 0.15f * sinf(gustPh * 1.13f + 1.0f) + windGust;
                    float c = 0.004f + 0.01f * gust;
                    wl1 += (nz() - wl1) * c; wl2 += (wl1 - wl2) * c; wr1 += (nz() - wr1) * c; wr2 += (wr1 - wr2) * c;
                    float L = wl2 * 3.2f * wv * gust, R = wr2 * 3.2f * wv * gust;
                    // stream: bandpassed noise with burble
                    float n1 = nz(), n2 = nz();
                    sl += (n1 - sl) * 0.25f; sbl += (sl - sbl) * 0.05f; sr_ += (n2 - sr_) * 0.25f; sbr += (sr_ - sbr) * 0.05f;
                    float burble = 0.7f + 0.3f * sinf(gustPh * 5.3f + sinf(gustPh * 2.1f) * 3);
                    float sL = (sl - sbl) * sv * burble * 0.5f, sR = (sr_ - sbr) * sv * burble * 0.5f;
                    L += sL * (1 - fmaxf(0, streamPan)); R += sR * (1 + fminf(0, streamPan));
                    for (size_t k = 0; k < voices.size();) {
                        float vl, vr; if (voice(voices[k], vl, vr)) { L += vl; R += vr; k++; } else { voices[k] = voices.back(); voices.pop_back(); }
                    }
                    L *= master; R *= master;
                    o[i * 2] = (short)clampf(L * 26000, -32767, 32767); o[i * 2 + 1] = (short)clampf(R * 26000, -32767, 32767);
                }
                waveOutWrite(wo, &hdr[b], sizeof hdr[b]);
            }
        }
    }
};

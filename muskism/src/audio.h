// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
// Wind, rocket rumble and the warp hum follow the game; a small chiptune loops underneath.
#pragma once
#include "base.h"
#include <mmsystem.h>

enum Snd { S_LAUNCH, S_COIN, S_HIT, S_RING, S_BOING, S_BUY, S_NO, S_UI, S_MILE, S_THUD, S_DIE, S_WIN, S_FUEL, S_FINE, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float gain; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0;
    volatile bool quit = false; bool ok = false;
    volatile float wind = 0, rocket = 0, warp = 0, music = 1, drums = 0, master = .8f;
    u32 rs = 12345; float w1 = 0, w2 = 0, r1 = 0, r2 = 0, sw = 0, sr = 0, swp = 0, sd = 0; double wph = 0, mt = 0, arpPh = 0, bassPh = 0, kickPh = 0; long lastStep = -1; float arpF = 0, bassF = 0;

    float n() { rs = rs * 1664525u + 1013904223u; return ((rs >> 9) & 0x7FFF) / 16383.5f - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size();
        for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 40.0f); snd[id][i] *= e / pk; }
    }
    static float S(float f, float t) { return sinf(2 * PI * f * t); }
    static float SQ(float f, float t) { return fmodf(f * t, 1.0f) < .5f ? 1.0f : -1.0f; }
    void synth() {
        float a = 0, b = 0;
        make(S_LAUNCH, 1.1f, [&](float t) { float x = n(); a += (x - a) * (.04f + .35f * expf(-t * 7)); b += (a - b) * .05f; return a * 1.6f * expf(-t * 2.5f) + b * 3 * expf(-t * 2) + S(90 - 50 * t, t) * expf(-t * 4) * .8f; }); a = b = 0;
        make(S_COIN, .32f, [&](float t) { float f = t < .07f ? 988.0f : 1319.0f; return (S(f, t) + .35f * SQ(f, t) * .4f) * expf(-t * 8); });
        make(S_HIT, .4f, [&](float t) { float x = n(); a += (x - a) * .12f; return a * 2.5f * expf(-t * 14) + S(85 - 40 * t, t) * expf(-t * 10) + x * .3f * expf(-t * 60); }); a = 0;
        make(S_RING, .55f, [&](float t) { return (S(300 + 1800 * t * t, t) * .7f + S(600 + 3600 * t * t, t) * .3f) * sinf(PI * t / .55f); });
        make(S_BOING, .55f, [&](float t) { return S(170 + 90 * sinf(t * 26) * expf(-t * 4), t) * expf(-t * 5); });
        make(S_BUY, .6f, [&](float t) { float f = t < .08f ? 523.0f : t < .16f ? 659.0f : t < .24f ? 784.0f : 1047.0f; return (S(f, t) + .25f * SQ(f, t)) * expf(-tmax(0.0f, t - .24f) * 7) + n() * .3f * expf(-t * 40); });
        make(S_NO, .22f, [&](float t) { return SQ(140, t) * .5f * expf(-t * 10); });
        make(S_UI, .06f, [&](float t) { return S(880, t) * expf(-t * 60); });
        make(S_MILE, 1.6f, [&](float t) {
            static const float nf[4] = { 392, 523.25f, 659.25f, 783.99f }; int k = tmin(3, (int)(t / .11f)); float lt = t - k * .11f, f = nf[k];
            float env = k < 3 ? expf(-lt * 6) : expf(-lt * 2.2f); return (S(f, t) + .5f * S(f * 2, t) + .25f * SQ(f, t) * .5f) * env + (k == 3 ? (S(f * .5f, t) + S(f * 1.26f, t)) * .4f * expf(-lt * 2) : 0.0f);
        });
        make(S_THUD, .25f, [&](float t) { a += (n() - a) * .07f; return a * 3 * expf(-t * 22) + S(60, t) * expf(-t * 25); }); a = 0;
        make(S_DIE, 1.8f, [&](float t) { float f = 420 * expf(-t * 1.3f); return (S(f, t) + .5f * S(f * 1.5f, t)) * expf(-t * 1.4f) * (.7f + .3f * S(7, t)); });
        make(S_WIN, 3.5f, [&](float t) { float trem = .75f + .25f * S(5, t); return (S(261.6f, t) + S(329.6f, t) + S(392, t) + S(523.3f, t) * .8f + S(130.8f, t)) * trem * tmin(1.0f, t * 8) * expf(-t * .6f); });
        make(S_FUEL, .35f, [&](float t) { return S(260 + 160 * sinf(t * 45), t) * expf(-t * 8); });
        make(S_FINE, .7f, [&](float t) { return (SQ(t < .2f ? 220.0f : 165.0f, t) * .4f + S(t < .2f ? 220.0f : 165.0f, t)) * expf(-tmax(0.0f, t - .2f) * 5); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    float musicSample() {
        const double STEP = 60.0 / 132 / 4; long s = (long)(mt / STEP); float ts = (float)(mt - s * STEP); int st16 = (int)(s % 16), bar = (int)((s / 16) % 4);
        static const float roots[4] = { 110.0f, 87.31f, 130.81f, 98.0f }; static const int minor[4] = { 1, 0, 0, 0 };
        if (s != lastStep) {
            lastStep = s; static const int pat[8] = { 0, 1, 2, 3, 2, 1, 2, 1 }; int ti = pat[st16 % 8]; int third = minor[bar] ? 3 : 4;
            int semi = ti == 0 ? 0 : ti == 1 ? third : ti == 2 ? 7 : 12; arpF = roots[bar] * 4 * powf(2.0f, semi / 12.0f); bassF = roots[bar] * ((st16 / 2) % 2 ? 2.0f : 1.0f);
            if (st16 % 4 == 0) kickPh = 0;
        }
        arpPh += arpF / RATE; bassPh += bassF / RATE;
        float arp = (fmod(arpPh, 1.0) < .25 ? 1.0f : -1.0f) * expf(-ts * 16) * .09f;
        float bt = (float)fmod(mt, STEP * 2), bp = (float)fmod(bassPh, 1.0); float bass = (4 * fabsf(bp - .5f) - 1) * expf(-bt * 4) * .26f;
        float m = arp + bass;
        sd += (drums - sd) * .0005f;
        if (sd > .01f) {
            float kt = (float)fmod(mt, STEP * 4); kickPh += (45 + 140 * expf(-kt * 35)) / RATE; float kick = sinf(2 * PI * (float)kickPh) * expf(-kt * 9) * .5f;
            float x = n(); float snare = (st16 == 4 || st16 == 12) ? x * expf(-ts * 16) * .2f : 0.0f; float hat = (st16 % 4 == 2) ? x * expf(-ts * 70) * .08f : 0.0f;
            m += (kick + snare + hat) * sd;
        }
        mt += 1.0 / RATE; return m;
    }
    void mixInto(short* o) {
        static float m[N * 2]; float mv = music;
        for (int i = 0; i < N; i++) {
            float x = n();
            sw += (wind - sw) * .0008f; w1 += (x - w1) * (.015f + .09f * sw); w2 += (w1 - w2) * .25f; float ws = w2 * sw * 1.4f;
            sr += (rocket - sr) * .003f; r1 += (n() - r1) * .09f; r2 += (r1 - r2) * .02f; float rk = (r1 * .7f + r2 * 2.6f + (x > .97f ? x * .6f : 0.0f)) * sr * .8f;
            swp += (warp - swp) * .001f; wph += (55 + 25 * swp) / RATE; float wp = (sinf(2 * PI * (float)wph) + .5f * sinf(4.02f * PI * (float)wph) + .25f * sinf(8.1f * PI * (float)wph)) * swp * .3f;
            float mu = mv > 0 ? musicSample() * mv : 0.0f;
            m[i * 2] = ws + rk + wp + mu; m[i * 2 + 1] = ws * .9f + rk + wp + mu;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) {
            Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * v.gain; m[i * 2] += x; m[i * 2 + 1] += x; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++;
        }
        LeaveCriticalSection(&cs);
        float vol = master; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * .5f); o[i] = (short)(clampf(x, -1, 1) * 30000); }
    }
    void init() {
        InitializeCriticalSection(&cs); synth();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr);
        for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() {
        if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev);
        for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false;
    }
    void play(int id, float gain = 1, float rate = 1) {
        if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.gain = gain * .55f;
        EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs);
    }
};

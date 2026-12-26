// audio.h - everything is synthesised at startup. Beds (wind roar, plane engine, canopy flutter) are generated live
// in the mixer from parameters the game sets each frame. There is no music.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_RING, S_GOLD, S_MISS, S_GATE, S_DEPLOY, S_HARD, S_LAND, S_THUD, S_SPLASH, S_CHEER, S_BEEP, S_UI, S_UI2, S_JUMP, S_MEDAL, S_TALLY, S_GREEN, S_CRACK, S_SPLAT, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume; u32 r;
    volatile float windK, windHi, engineK, flutterK;
    float w1, w2, w3, wl, enPh, en2, flPh, gust;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void synth() {
        r = 4242; float a = 0, b = 0;
        auto bellish = [&](float t, float f, float dec) { return (sinf(2 * PI * f * t + 1.2f * sinf(2 * PI * f * 3.5f * t) * expf(-t * 8)) + 0.3f * sinf(2 * PI * f * 2 * t)) * expf(-t * dec); };
        make(S_RING, 0.6f, [&](float t) { float u = t - 0.07f; return bellish(t, 1046.5f, 7) * 0.7f + (u > 0 ? bellish(u, 1568, 6) : 0); });
        make(S_GOLD, 1.0f, [&](float t) { float s = 0; const float NT[4] = { 1046.5f, 1318.5f, 1568, 2093 }; for (int k = 0; k < 4; k++) { float u = t - k * 0.06f; if (u > 0) s += bellish(u, NT[k], 5); } return s; });
        a = 0; make(S_MISS, 0.45f, [&](float t) { float f = 220 - 90 * t; a += f / RATE; float sq = fmodf(a, 1.0f) < 0.5f ? 1.0f : -1.0f; return sq * expf(-t * 5) * (1 - smooth(0.3f, 0.45f, t)); });
        make(S_GATE, 0.7f, [&](float t) { float u = t - 0.09f; return bellish(t, 784, 6) + (u > 0 ? bellish(u, 1175, 5) * 0.8f : 0); });
        a = b = 0; make(S_DEPLOY, 1.6f, [&](float t) { float x = n(); float cut = 0.05f + 0.35f * smooth(0.0f, 0.9f, t) * (1 - smooth(1.0f, 1.6f, t)); a += (x - a) * cut; b += (a - b) * cut;
            float flap = 0.6f + 0.4f * sinf(t * 70 * (1 - t * 0.4f)); float pop = t > 0.95f ? expf(-(t - 0.95f) * 18) * sinf(2 * PI * 70 * (t - 0.95f)) * 2.5f : 0; return b * 3 * flap * smooth(0.0f, 0.2f, t) + pop; });
        a = 0; make(S_HARD, 0.7f, [&](float t) { float x = n(); a += (x - a) * 0.08f; return sinf(2 * PI * (60 + 30 * expf(-t * 10)) * t) * expf(-t * 6) * 1.5f + a * expf(-t * 9) * 3; });
        a = 0; make(S_LAND, 0.4f, [&](float t) { float x = n(); a += (x - a) * 0.12f; return sinf(2 * PI * 80 * t) * expf(-t * 18) + a * expf(-t * 14) * 2.5f; });
        a = 0; make(S_THUD, 0.8f, [&](float t) { float x = n(); a += (x - a) * 0.05f; return sinf(2 * PI * (50 + 40 * expf(-t * 20)) * t) * expf(-t * 7) * 2 + a * expf(-t * 8) * 4; });
        a = b = 0; make(S_SPLASH, 1.0f, [&](float t) { float x = n(); float cut = 0.4f * expf(-t * 5) + 0.03f; a += (x - a) * cut; b += (a - b) * 0.5f; float bub = 0; for (int k = 0; k < 4; k++) { float u = t - 0.08f - k * 0.11f; if (u > 0) bub += sinf(2 * PI * (500 + k * 170 + 900 * u) * u) * expf(-u * 30) * 0.4f; } return b * tmin(1.0f, t * 200) * expf(-t * 4) * 2 + bub; });
        {   float vf[10], vp[10], b1[10], b2[10]; for (int k = 0; k < 10; k++) { vf[k] = 150 + 170 * rnd01(r); vp[k] = 0; b1[k] = b2[k] = 0; } a = 0;
            make(S_CHEER, 2.4f, [&](float t) { float s = 0; for (int k = 0; k < 10; k++) { vp[k] += (vf[k] * (1 + 0.15f * sinf(t * (3 + k) + k))) / RATE; float saw = (vp[k] - floorf(vp[k])) * 2 - 1; float x = saw * 0.5f + n() * 0.8f; float f = 0.06f + 0.05f * sinf(t * (2 + k * 0.3f) + k); b1[k] += (x - b1[k]) * f; b2[k] += (b1[k] - b2[k]) * f; s += (b1[k] - b2[k]); }
                float env = tmin(1.0f, t * 6) * (1 - smooth(1.1f, 2.4f, t)); float rate = 16 * (1 - smooth(0.5f, 2.2f, t)); if (rnd01(r) < rate / RATE) a = 1; a *= 0.9985f; return s * env * 0.25f + n() * a * a * 0.9f; }); }
        make(S_BEEP, 0.12f, [&](float t) { float sq = fmodf(t * 2400, 1.0f) < 0.5f ? 1.0f : -1.0f; return sq * (t < 0.1f ? 1.0f : 0.0f); });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 1320 * t) * expf(-t * 50); });
        make(S_UI2, 0.18f, [&](float t) { float f = t < 0.06f ? 880.0f : 1320.0f; return (sinf(2 * PI * f * t) + 0.3f * sinf(4 * PI * f * t)) * expf(-fmodf(t, 0.06f) * 25); });
        a = b = 0; make(S_JUMP, 1.1f, [&](float t) { float x = n(); float cut = 0.02f + 0.3f * t; a += (x - a) * cut; b += (a - b) * cut; return (a - b) * 4 * smooth(0.0f, 0.5f, t) * (1 - smooth(0.8f, 1.1f, t)); });
        make(S_MEDAL, 1.8f, [&](float t) { const float NT[5] = { 72, 76, 79, 84, 88 }; float s = 0; for (int k = 0; k < 5; k++) { float u = t - k * 0.09f; if (u > 0) s += bellish(u, mtof(NT[k]), k == 4 ? 1.8f : 5); } return s; });
        make(S_TALLY, 0.05f, [&](float t) { return sinf(2 * PI * 1900 * t) * expf(-t * 90); });
        a = b = 0; make(S_CRACK, 0.42f, [&](float t) { float x = n(), u = (t - 0.10f) / 0.055f, cut = 0.10f + 0.55f * expf(-u * u); a += (x - a) * cut; b += (a - b) * 0.12f; float snap = t > 0.095f ? n() * expf(-(t - 0.095f) * 160) * 1.3f : 0; return (a - b) * (0.15f + expf(-u * u * 0.35f)) * 1.6f * (1 - smooth(0.25f, 0.42f, t)) + snap; });      // the air slapping past something close
        {   float lo = 0, bd = 0, ph1 = 0; make(S_SPLAT, 1.1f, [&](float t) {      // a lump of wet clay on a board: the slap, the squelch as it spreads, and a few bits that land late
                float x = n(), f = 260 + 900 * expf(-t * 16) + 260 * smooth(0.10f, 0.34f, t), g = 2 * sinf(PI * f / RATE); lo += g * bd; bd += g * (x - lo - 0.32f * bd); float wet = bd * (expf(-t * 13) * 1.6f + 0.55f * smooth(0.05f, 0.12f, t) * expf(-(t - 0.05f) * 9) * (0.55f + 0.45f * sinf(2 * PI * 31 * t * (1 - 0.6f * t))));
                ph1 += (46 + 95 * expf(-t * 26)) / RATE; float body = sinf(2 * PI * ph1) * expf(-t * 11) * 2.2f, late = 0; const float AT[5] = { 0.36f, 0.45f, 0.58f, 0.66f, 0.85f }; for (int k = 0; k < 5; k++) { float u = t - AT[k]; if (u > 0) late += (sinf(2 * PI * (150 + 40 * k) * u) * 0.5f + x * 0.35f) * expf(-u * 70) * (0.5f - 0.06f * k); } return body + wet * 1.5f + late; }); }
        make(S_GREEN, 0.5f, [&](float t) { return (sinf(2 * PI * 660 * t) + sinf(2 * PI * 990 * t) * 0.5f) * (t < 0.2f || (t > 0.28f && t < 0.48f) ? 1.0f : 0.0f) * 0.6f; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    void mixInto(short* o) {
        static float m[N * 2];
        float wk = windK, wh = windHi, ek = engineK, fk = flutterK;
        for (int i = 0; i < N; i++) {
            // wind: two band-limited noises, brighter and louder with speed, with slow gusting
            float x = n(); gust += (rnd01(r) - 0.5f) * 0.0004f; gust *= 0.9999f; float g = 1 + gust * 20;
            float cut = 0.02f + 0.25f * wh; w1 += (x - w1) * cut; w2 += (w1 - w2) * cut; w3 += (x - w3) * 0.006f;
            float wind = ((w1 - w2) * 2.2f + w3 * 3.0f * (1 - wh)) * wk * g;
            // engine: a detuned buzzy drone with a prop beat
            enPh += 52.0f / RATE; en2 += 78.3f / RATE; float buzz = (enPh - floorf(enPh)) * 2 - 1 + 0.6f * sinf(2 * PI * en2); wl += (buzz - wl) * 0.05f;
            float eng = wl * (0.7f + 0.3f * sinf(enPh * 2 * PI / 4)) * ek * 0.5f;
            // canopy flutter: noise chopped at a few tens of Hz
            flPh += (18 + 10 * wh) / RATE; float flu = n() * (0.5f + 0.5f * sinf(2 * PI * flPh)) * fk * 0.12f;
            m[i * 2] = wind * 0.35f + eng + flu; m[i * 2 + 1] = wind * 0.33f + eng * 0.9f + flu;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol) {
        ok = false; volume = vol; quit = false; windK = windHi = engineK = flutterK = 0; w1 = w2 = w3 = wl = enPh = en2 = flPh = gust = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void addLocked(int id, float l, float rr, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 64) voices.push_back(v); }
    void add(int id, float l, float rr, float rate, float delay) { if (!ok) return; EnterCriticalSection(&cs); addLocked(id, l, rr, rate, delay); LeaveCriticalSection(&cs); }
    void play(int id, float g, float rate = 1, float delay = 0) { add(id, g, g, rate, delay); }
};

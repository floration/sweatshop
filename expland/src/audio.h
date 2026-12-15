// audio.h - waveOut mixer on its own thread. Every sound is synthesized at start-up; the mower's engine and the
// police sirens are generated live, and the two music loops (garage and rampage) are rendered once into buffers.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_WOOD, S_BRICK, S_CONCRETE, S_GLASS, S_COLLAPSE, S_METAL, S_HORN, S_CASH, S_BUY, S_CLICK, S_HIT, S_BOOM, S_SNAP, S_SPLASH, S_TURBO, S_BEEP, S_DENY, S_THUD, S_COUNT };

struct Audio {
    static const int RATE = 44100, BUFS = 4, FRAMES = 1024;
    struct Sample { std::vector<float> d; };
    struct Voice { const Sample* s; double pos; float rate, l, r; int delay; };
    Sample snd[S_COUNT]; std::vector<float> music[2]; double musPos = 0; int song = -1; float musVol = 0, musTarget = 0;
    std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][FRAMES * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false;
    float volume = 0.8f, musicVolume = 0.5f; u32 r = 12345;
    // live sources
    volatile float engRpm = 0, engLoad = 0, engSize = 0, engOn = 0, siren = 0, sirenPan = 0, rumble = 0;
    float engPh = 0, engEnv = 0, engLp = 0, engHum = 0, sirPh = 0, sirT = 0, rumLp = 0, rumLp2 = 0;

    float n() { return rnd01(r) * 2 - 1; }
    static float tri(float p) { p = p - floorf(p); return p < .5f ? p * 4 - 1 : 3 - p * 4; }
    static float sq(float p) { p = p - floorf(p); return p < .5f ? 1.f : -1.f; }
    std::vector<float>& mk(int id, float sec) { snd[id].d.assign((size_t)(sec * RATE), 0.f); return snd[id].d; }

    void synth() {
        float lp, lp2, ph;
        { auto& d = mk(S_WOOD, .45f); lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .35f; float crack = t < .012f ? n() : 0; d[i] = (lp * expf(-t * 14) * .8f + crack * .9f + sinf(t * 2 * PI * 140 * (1 - t)) * expf(-t * 25) * .5f); } }
        { auto& d = mk(S_BRICK, .6f); lp = lp2 = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .12f; lp2 += (n() - lp2) * .5f; float grit = (rnd01(r) < .004f * expf(-t * 5)) ? n() * 2 : 0; d[i] = lp * expf(-t * 8) * 1.3f + lp2 * expf(-t * 30) * .4f + grit * .5f + sinf(t * 2 * PI * 70) * expf(-t * 18) * .6f; } }
        { auto& d = mk(S_CONCRETE, .8f); lp = lp2 = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .06f; lp2 += (n() - lp2) * .3f; float grit = (rnd01(r) < .006f * expf(-t * 4)) ? n() * 2 : 0; d[i] = lp * expf(-t * 5) * 1.8f + lp2 * expf(-t * 20) * .3f + grit * .4f + sinf(t * 2 * PI * 48 * (1 - t * .3f)) * expf(-t * 9) * .9f; } }
        { auto& d = mk(S_GLASS, .9f); for (size_t i = 0; i < d.size(); i++) d[i] = 0; for (int k = 0; k < 14; k++) { float t0 = rnd01(r) * .35f, f = 2400 + rnd01(r) * 4200, a = .25f + rnd01(r) * .3f; for (size_t i = (size_t)(t0 * RATE); i < d.size(); i++) { float t = i / (float)RATE - t0; d[i] += sinf(t * 2 * PI * f) * expf(-t * 22) * a; } }
            lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp = n(); d[i] += lp * expf(-t * 30) * .5f; } }
        { auto& d = mk(S_COLLAPSE, 3.2f); lp = lp2 = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .02f; lp2 += (n() - lp2) * .15f; float env = smooth(0, .15f, t) * expf(-t * 1.1f); float grit = (rnd01(r) < .01f * env) ? n() * 2.5f : 0; d[i] = lp * env * 4.0f + lp2 * env * .7f + grit * .4f + sinf(t * 2 * PI * (36 - t * 6)) * env * .7f; } }
        { auto& d = mk(S_METAL, .7f); for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; float e = expf(-t * 9); d[i] = (sinf(t * 2 * PI * 310) * .5f + sinf(t * 2 * PI * 743) * .35f + sinf(t * 2 * PI * 1290) * .25f) * e + n() * expf(-t * 40) * .7f; } }
        { auto& d = mk(S_HORN, .5f); for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; float e = smooth(0, .02f, t) * smooth(.5f, .42f, t); d[i] = (sq(t * 392) * .5f + sq(t * 466) * .5f) * e * .35f; } }
        { auto& d = mk(S_CASH, .5f); for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; float f = t < .07f ? 1568 : 2093; float tt = t < .07f ? t : t - .07f; d[i] = (sinf(t * 2 * PI * f) + .3f * sinf(t * 2 * PI * f * 2.01f)) * expf(-tt * 9) * .4f; } }
        { auto& d = mk(S_BUY, .8f); lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; float a = t < .05f ? n() * expf(-t * 60) : 0; float b = t > .12f ? (sinf(t * 2 * PI * 2637) + sinf(t * 2 * PI * 3520) * .6f) * expf(-(t - .12f) * 6) * .35f : 0; lp += (n() - lp) * .2f; d[i] = a * .8f + b + lp * (t > .06f && t < .1f ? .5f : 0); } }
        { auto& d = mk(S_CLICK, .05f); for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; d[i] = sq(t * 1200) * expf(-t * 120) * .3f; } }
        { auto& d = mk(S_HIT, .5f); lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .1f; d[i] = lp * expf(-t * 12) * 1.2f + sinf(t * 2 * PI * 90 * (1 - t)) * expf(-t * 10) * .8f + (sinf(t * 2 * PI * 520) * .3f) * expf(-t * 15); } }
        { auto& d = mk(S_BOOM, 1.6f); lp = lp2 = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .05f; lp2 += (n() - lp2) * .4f; d[i] = lp * expf(-t * 3) * 3.0f + lp2 * expf(-t * 18) * .8f + sinf(t * 2 * PI * 55 * (1 - t * .4f)) * expf(-t * 4) * .8f; } }
        { auto& d = mk(S_SNAP, .25f); lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .6f; d[i] = lp * expf(-t * 40) * .9f + sinf(t * 2 * PI * 600 * (1 - t * 2)) * expf(-t * 35) * .3f; } }
        { auto& d = mk(S_SPLASH, 1.2f); lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .45f; d[i] = (n() - lp) * smooth(0, .05f, t) * expf(-t * 2.5f) * .6f; } }
        { auto& d = mk(S_TURBO, .8f); lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * (.05f + t * .3f); d[i] = lp * smooth(0, .1f, t) * expf(-t * 3) * 1.4f + sq(t * (80 + t * 160)) * expf(-t * 4) * .15f; } }
        { auto& d = mk(S_BEEP, .2f); for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; d[i] = sq(t * 880) * smooth(.2f, .17f, t) * .2f; } }
        { auto& d = mk(S_DENY, .5f); for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; float f = t < .2f ? 220 : 165; d[i] = sq(t * f) * .25f * smooth(.5f, .45f, t); } }
        { auto& d = mk(S_THUD, .4f); lp = 0; for (size_t i = 0; i < d.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .08f; d[i] = lp * expf(-t * 18) * 1.4f + sinf(t * 2 * PI * 60) * expf(-t * 14) * .8f; } }
        (void)ph;
        renderSongs();
    }
    // two loops: a lazy garage shuffle, and a stomping rampage riff
    void renderSongs() {
        for (int s = 0; s < 2; s++) {
            float bpm = s ? 138.f : 96.f; float step = 60.f / bpm / 4; int steps = 16 * 8; size_t N = (size_t)(steps * step * RATE); auto& m = music[s]; m.assign(N * 2, 0.f);
            auto add = [&](size_t at, float l, float rr, const std::vector<float>& w, float g) { for (size_t i = 0; i < w.size() && at + i < N; i++) { m[(at + i) * 2] += w[i] * g * l; m[(at + i) * 2 + 1] += w[i] * g * rr; } };
            std::vector<float> kick((size_t)(.35f * RATE)), snare((size_t)(.25f * RATE)), hat((size_t)(.05f * RATE));
            for (size_t i = 0; i < kick.size(); i++) { float t = i / (float)RATE; kick[i] = sinf(2 * PI * (50 * t + 90 * (1 - expf(-t * 30)) / 30)) * expf(-t * 9); }
            float lp = 0; for (size_t i = 0; i < snare.size(); i++) { float t = i / (float)RATE; lp += (n() - lp) * .6f; snare[i] = lp * expf(-t * 16) * .7f + sinf(t * 2 * PI * 190) * expf(-t * 25) * .4f; }
            for (size_t i = 0; i < hat.size(); i++) { float t = i / (float)RATE; hat[i] = n() * expf(-t * 80) * .3f; }
            // bass and riff in E minor-ish: root notes per bar
            static const int roots[2][8] = { { 40, 40, 43, 45, 40, 40, 38, 35 }, { 40, 40, 43, 41, 40, 40, 45, 43 } };
            for (int k = 0; k < steps; k++) {
                size_t at = (size_t)(k * step * RATE); int bar = k / 16, st = k % 16; int root = roots[s][bar];
                if (s == 0) {   // garage: swung shuffle, kick on 1 and 3, brushed snare on 2 and 4, walking bass
                    if (st == 0 || st == 8 || st == 10) add(at, .8f, .8f, kick, .55f);
                    if (st == 4 || st == 12) add(at, .7f, .9f, snare, .35f);
                    if (st % 2 == 0) add(at + (st % 4 == 2 ? (size_t)(step * .3f * RATE) : 0), .6f, 1, hat, .5f);
                    if (st % 4 == 0) { static const int walk[4] = { 0, 3, 7, 10 }; float f = 440.f * powf(2.f, (root + walk[st / 4] - 69) / 12.f); size_t L = (size_t)(step * 3.6f * RATE); for (size_t i = 0; i < L && at + i < N; i++) { float t = i / (float)RATE; float w = (tri(t * f) * .7f + sq(t * f) * .15f) * expf(-t * 3) * .3f; m[(at + i) * 2] += w; m[(at + i) * 2 + 1] += w; } }
                    if (st == 6 || st == 14) { float f = 440.f * powf(2.f, (root + 24 + (st == 6 ? 7 : 3) - 69) / 12.f); size_t L = (size_t)(step * 2 * RATE); for (size_t i = 0; i < L && at + i < N; i++) { float t = i / (float)RATE; float w = sinf(t * 2 * PI * f) * expf(-t * 8) * .08f; m[(at + i) * 2] += w * .6f; m[(at + i) * 2 + 1] += w; } }
                } else {        // rampage: four on the floor, backbeat, chugging power-chord bass
                    if (st % 4 == 0) add(at, .9f, .9f, kick, .7f);
                    if (st == 4 || st == 12) add(at, .8f, .8f, snare, .55f);
                    if (st == 15 && bar % 2) add(at, .8f, .8f, snare, .3f);
                    add(at, .5f, 1, hat, st % 2 ? .3f : .5f);
                    static const int pat[16] = { 0, 0, 12, 0, 0, 0, 10, 0, 0, 0, 7, 0, 5, 0, 3, 0 };
                    float f = 440.f * powf(2.f, (root + pat[st] - 69) / 12.f); size_t L = (size_t)(step * .9f * RATE);
                    lp = 0; for (size_t i = 0; i < L && at + i < N; i++) { float t = i / (float)RATE; float raw = sq(t * f) + sq(t * f * 1.498f) * .7f + sq(t * f * .5f) * .5f; lp += (raw - lp) * .18f; float w = lp * expf(-t * 4) * .12f; m[(at + i) * 2] += w; m[(at + i) * 2 + 1] += w; }
                }
            }
            for (auto& x : m) x = tanhf(x * .9f);
        }
    }
    void mixInto(short* o) {
        static float acc[FRAMES * 2]; memset(acc, 0, sizeof acc);
        EnterCriticalSection(&cs);
        for (size_t i = 0; i < voices.size();) {
            Voice& v = voices[i]; bool done = false;
            for (int f = 0; f < FRAMES; f++) { if (v.delay > 0) { v.delay--; continue; } size_t p = (size_t)v.pos; if (p + 1 >= v.s->d.size()) { done = true; break; } float fr = (float)(v.pos - p); float s = v.s->d[p] * (1 - fr) + v.s->d[p + 1] * fr; acc[f * 2] += s * v.l; acc[f * 2 + 1] += s * v.r; v.pos += v.rate; }
            if (done) { voices[i] = voices.back(); voices.pop_back(); } else i++;
        }
        LeaveCriticalSection(&cs);
        // engine: a one-cylinder putter that grows into a diesel as the machine is upgraded
        float rpm = engRpm, load = engLoad, size = engSize, on = engOn;
        float base = lerpf(22.f, 11.f, size) + rpm * lerpf(48.f, 30.f, size);
        for (int f = 0; f < FRAMES; f++) {
            if (on > 0.001f) {
                engPh += base / RATE; if (engPh >= 1) { engPh -= 1; engEnv = 1; }
                engEnv *= expf(-lerpf(90.f, 45.f, size) / RATE * (1 + rpm));
                float pop = (n() * .6f + sq(engPh * 3) * .5f) * engEnv; engLp += (pop - engLp) * lerpf(.25f, .08f, size);
                engHum += base * 2 / RATE; float hum = tri(engHum) * .08f * (.4f + rpm);
                float e = (engLp * (0.6f + load * .6f) + hum) * on * .55f; acc[f * 2] += e; acc[f * 2 + 1] += e;
            }
            if (siren > 0.001f) {
                sirT += 1.f / RATE; float fq = fmodf(sirT, 1.0f) < .5f ? 960.f : 720.f; sirPh += fq / RATE;
                float s = (tri(sirPh) * .7f + sq(sirPh) * .15f) * siren * .12f; acc[f * 2] += s * (1 - sirenPan) * .7f; acc[f * 2 + 1] += s * (1 + sirenPan) * .7f;
            }
            if (rumble > 0.001f) { rumLp += (n() - rumLp) * .015f; rumLp2 += (rumLp - rumLp2) * .1f; float s = rumLp2 * rumble * 3.f; acc[f * 2] += s; acc[f * 2 + 1] += s; }
        }
        // music
        if (song >= 0 && !music[song].empty()) {
            size_t N = music[song].size() / 2;
            for (int f = 0; f < FRAMES; f++) { musVol += (musTarget - musVol) * .0002f; size_t p = (size_t)musPos % N; acc[f * 2] += music[song][p * 2] * musVol; acc[f * 2 + 1] += music[song][p * 2 + 1] * musVol; musPos += 1; }
        }
        for (int i = 0; i < FRAMES * 2; i++) { float x = acc[i] * volume; x = x / (1 + fabsf(x) * .3f); o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    static DWORD WINAPI thunk(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void init(float vol, float mus) {
        volume = vol; musicVolume = mus; InitializeCriticalSection(&cs); synth();
        WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = RATE; wf.wBitsPerSample = 16; wf.nBlockAlign = 4; wf.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("no audio device"); return; }
        for (int i = 0; i < BUFS; i++) { memset(&hdr[i], 0, sizeof(WAVEHDR)); memset(buf[i], 0, sizeof buf[i]); hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thunk, this, 0, 0);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g, float pan = 0, float rate = 1, float delay = 0) {
        if (!ok || g < .003f) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = g * sqrtf(.5f * (1 - pan)) * 1.41f; v.r = g * sqrtf(.5f * (1 + pan)) * 1.41f; v.delay = (int)(delay * RATE);
        EnterCriticalSection(&cs); if (voices.size() < 64) voices.push_back(v); LeaveCriticalSection(&cs);
    }
    void setSong(int s, float vol) { if (s != song) { EnterCriticalSection(&cs); song = s; musPos = 0; musVol = 0; LeaveCriticalSection(&cs); } musTarget = vol * musicVolume; }
};

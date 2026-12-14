// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
// Music is a small live sequencer (pad, FM e-piano, arp, lead, bass, drums over an 8-bar progression in A minor)
// whose instruments crossfade by mood: shop, flight, space, victory. A ping-pong delay and a Schroeder reverb
// glue it together. Wind, rocket and warp drones follow the game.
#pragma once
#include "base.h"
#include <mmsystem.h>

enum Snd { S_LAUNCH, S_COIN, S_HIT, S_RING, S_BOING, S_BUY, S_NO, S_UI, S_MILE, S_THUD, S_DIE, S_WIN, S_FUEL, S_FINE,
           S_TICK, S_BOOM, S_SPLASH, S_WHOOSH, S_ZAP, S_SPRING, S_STAMP, S_FLIP, S_HOVER, S_COUNT };
enum Mood { MOOD_SHOP, MOOD_FLIGHT, MOOD_SPACE, MOOD_WIN, MOOD_SILENT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4, DLEN = 16538;
    struct Voice { const std::vector<float>* s; double pos, rate; float gl, gr; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0;
    volatile bool quit = false; bool ok = false;
    volatile float wind = 0, rocket = 0, rocketPitch = 1, warp = 0, music = 1, master = .8f; volatile int mood = MOOD_SHOP;
    u32 rs = 12345;
    // drones
    float w1 = 0, w2 = 0, gust = .5f, r1 = 0, r2 = 0, sw = 0, sr = 0, swp = 0; double wph = 0;
    // sequencer
    double mt = 0; long lastStep = -1; float gain[6] = { 0, 0, 0, 0, 0, 0 };
    double padPh[6] = {}, epPh[3] = {}, arpPh = 0, leadPh = 0, bassPh = 0, kickPh = 0;
    float padF[3] = { 220, 261, 330 }, epF[3] = { 440, 523, 659 }, arpF = 440, leadF = 440, bassF = 110;
    float epT = 9, arpT = 9, leadT = 9, bassT = 9, kickT = 9, snT = 9, hatT = 9, leadOn = 0, padLP = 0, arpLP = 0, leadLP = 0, hatLP = 0, vib = 0;
    // effects
    std::vector<float> dl[2]; int dpos = 0; float comb[4][1700]; int cpos[4] = {}; float cfil[4] = {}; float ap[2][600]; int apos[2] = {};

    float n() { rs = rs * 1664525u + 1013904223u; return ((rs >> 9) & 0x7FFF) / 16383.5f - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size();
        for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 30.0f); snd[id][i] *= e / pk; }
    }
    static float S(float f, float t) { return sinf(2 * PI * f * t); }
    static float SQ(float f, float t) { return fmodf(f * t, 1.0f) < .5f ? 1.0f : -1.0f; }
    void synth() {
        float a = 0, b = 0, c = 0;
        make(S_LAUNCH, 1.3f, [&](float t) { float x = n(); a += (x - a) * (.04f + .4f * expf(-t * 7)); b += (a - b) * .05f; return a * 1.5f * expf(-t * 2.2f) + b * 3.2f * expf(-t * 1.8f) + S(85 - 45 * t, t) * expf(-t * 4) * .9f; }); a = b = 0;
        make(S_COIN, .34f, [&](float t) { float f = t < .065f ? 1318.5f : 1975.5f; return (S(f, t) + .3f * S(f * 2.01f, t) + .15f * SQ(f, t)) * expf(-t * 7.5f); });
        make(S_HIT, .45f, [&](float t) { float x = n(); a += (x - a) * .12f; return a * 2.6f * expf(-t * 13) + S(80 - 40 * t, t) * expf(-t * 9) * 1.1f + x * .35f * expf(-t * 55); }); a = 0;
        make(S_RING, .6f, [&](float t) { return (S(320 + 1700 * t * t, t) * .7f + S(640 + 3400 * t * t, t) * .3f) * sinf(PI * t / .6f) + n() * .15f * sinf(PI * t / .6f); });
        make(S_BOING, .6f, [&](float t) { return S(160 + 110 * sinf(t * 24) * expf(-t * 3.5f), t) * expf(-t * 4.5f); });
        make(S_BUY, .75f, [&](float t) { float f = t < .07f ? 784.0f : t < .14f ? 988.0f : t < .21f ? 1175.0f : 1568.0f; float bell = (S(f, t) + .4f * S(f * 2.76f, t) * expf(-t * 6)) * expf(-tmax(0.0f, t - .21f) * 5); return bell + n() * .35f * expf(-t * 35) + (t > .21f ? n() * .08f * expf(-(t - .21f) * 30) : 0.0f); });
        make(S_NO, .24f, [&](float t) { return (SQ(130, t) * .4f + S(130, t)) * expf(-t * 9); });
        make(S_UI, .07f, [&](float t) { return S(1250, t) * expf(-t * 55) + S(2500, t) * .3f * expf(-t * 90); });
        make(S_HOVER, .04f, [&](float t) { return S(2200, t) * expf(-t * 120); });
        make(S_MILE, 2.0f, [&](float t) {
            static const float nf[4] = { 523.25f, 659.25f, 783.99f, 1046.5f }; int k = tmin(3, (int)(t / .1f)); float lt = t - k * .1f, f = nf[k];
            float env = k < 3 ? expf(-lt * 7) : expf(-lt * 1.6f);
            float chord = k == 3 ? (S(261.6f, t) + S(329.6f, t) + S(392.0f, t)) * .35f * expf(-lt * 1.4f) : 0.0f;
            return (S(f, t) + .5f * S(f * 2, t) + .2f * SQ(f * .5f, t) * .3f) * env + chord;
        });
        make(S_THUD, .28f, [&](float t) { a += (n() - a) * .06f; return a * 3 * expf(-t * 20) + S(55, t) * expf(-t * 22); }); a = 0;
        make(S_DIE, 2.0f, [&](float t) { float f = 440 * expf(-t * 1.2f); return (S(f, t) + .5f * S(f * 1.5f, t)) * expf(-t * 1.3f) * (.7f + .3f * S(6, t)); });
        make(S_WIN, 4.0f, [&](float t) { float tr = .8f + .2f * S(5, t); return (S(261.6f, t) + S(329.6f, t) + S(392, t) + S(523.3f, t) * .8f + S(130.8f, t) + S(659.3f, t) * .5f * tmin(1.0f, t)) * tr * tmin(1.0f, t * 6) * expf(-t * .5f); });
        make(S_FUEL, .38f, [&](float t) { return S(250 + 170 * sinf(t * 45), t) * expf(-t * 7); });
        make(S_FINE, .8f, [&](float t) { float f = t < .22f ? 233.0f : 175.0f; return (SQ(f, t) * .35f + S(f, t)) * expf(-tmax(0.0f, t - .22f) * 4); });
        make(S_TICK, .03f, [&](float t) { return S(3000, t) * expf(-t * 160); });
        make(S_BOOM, 2.2f, [&](float t) { float x = n(); a += (x - a) * (.015f + .3f * expf(-t * 25)); c += (x - c) * .006f; return a * 2.5f * expf(-t * 3) + c * 6 * expf(-t * 1.5f) + S(45, t) * expf(-t * 3) * 1.5f; }); a = c = 0;
        make(S_SPLASH, .9f, [&](float t) { float x = n(); a += (x - a) * (.25f - .2f * t); b += (x - b) * .6f; return (b - a) * expf(-t * 4) * 1.4f + a * expf(-t * 6); }); a = b = 0;
        make(S_WHOOSH, .5f, [&](float t) { float x = n(); a += (x - a) * (.03f + .2f * sinf(PI * t / .5f)); return a * sinf(PI * t / .5f) * 2; }); a = 0;
        make(S_ZAP, .6f, [&](float t) { return (SQ(110 + 900 * expf(-t * 8), t) * .4f + S(55 + 1800 * expf(-t * 10), t)) * expf(-t * 3) + n() * .3f * expf(-t * 20); });
        make(S_SPRING, .55f, [&](float t) { return S(120 + 600 * t, t) * expf(-t * 4) * (1 + .5f * S(30, t)); });
        make(S_STAMP, .35f, [&](float t) { a += (n() - a) * .2f; return a * 3 * expf(-t * 25) + S(140, t) * expf(-t * 18) + S(1800, t) * .2f * expf(-t * 40); }); a = 0;
        make(S_FLIP, .4f, [&](float t) { return (S(600 + 900 * t, t) + S(900 + 1350 * t, t) * .5f) * expf(-t * 6); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    static float freqOf(float semi, float base) { return base * powf(2.0f, semi / 12.0f); }
    // music: returns a mono dry signal, *send gets the reverb send
    float musicSample(float& send) {
        static const float TG[5][6] = {   // pad, ep, arp, lead, bass, drums
            { .55f, .85f, .0f, .0f, .55f, .18f }, { .3f, .3f, .45f, .8f, .95f, 1 }, { .95f, 0, .6f, .3f, .35f, .22f }, { .6f, .7f, .6f, .9f, 1, 1 }, { 0, 0, 0, 0, 0, 0 } };
        int md = mood; if (md < 0 || md > 4) md = 0;
        for (int i = 0; i < 6; i++) gain[i] += (TG[md][i] - gain[i]) * .00003f;
        const double STEP = 60.0 / 118 / 4; long s = (long)(mt / STEP); int st16 = (int)(s % 16), bar = (int)((s / 16) % 8);
        static const int prog[8] = { 0, -4, 3, -2, 0, -4, -2, -5 }; static const int minor[8] = { 1, 0, 0, 0, 1, 0, 0, 0 };
        int root = prog[bar], third = minor[bar] ? 3 : 4;
        if (s != lastStep) {
            lastStep = s; int tones[3] = { root, root + third, root + 7 };
            if (st16 == 0) for (int i = 0; i < 3; i++) padF[i] = freqOf((float)tones[i], 220);
            if (st16 == 0 || st16 == 6 || st16 == 10) { for (int i = 0; i < 3; i++) epF[i] = freqOf((float)tones[i] + (i == 0 ? 12.0f : 0.0f), 220); epT = 0; }
            static const int arpPat[8] = { 0, 1, 2, 3, 2, 1, 2, 3 }; int ai = arpPat[st16 % 8]; arpF = freqOf((float)(ai == 3 ? root + 12 : tones[ai]), 440); arpT = 0;
            if (st16 % 2 == 0) { bassF = freqOf((float)root + ((st16 / 2) % 2 ? 12.0f : 0.0f), 55); bassT = 0; }
            if (st16 % 2 == 0) {
                u32 h = hash3((u32)bar, (u32)st16, (u32)(s / 128) % 2); static const int penta[7] = { 0, 3, 5, 7, 10, 12, 15 };
                if (h01(h) < (st16 % 4 == 0 ? .85f : .55f)) { int k = (int)(h01(hash32(h)) * 7) % 7; leadF = freqOf((float)penta[k], 440); leadT = 0; leadOn = 1; }
            }
            if (st16 % 4 == 0) { kickT = 0; kickPh = 0; }
            if (st16 == 4 || st16 == 12) snT = 0;
            hatT = 0;
        }
        float dt = 1.0f / RATE; epT += dt; arpT += dt; leadT += dt; bassT += dt; kickT += dt; snT += dt; hatT += dt;
        float out = 0;
        // pad: detuned saws through a soft lowpass
        if (gain[0] > .001f) {
            float p = 0; for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) { double& ph = padPh[i * 2 + j]; ph += padF[i] * (j ? 1.004 : .996) / RATE; ph -= floor(ph); p += (float)(ph * 2 - 1); }
            padLP += (p - padLP) * .035f; out += padLP * .09f * gain[0]; send += padLP * .06f * gain[0];
        }
        // e-piano: 1:1 FM with a decaying index
        if (gain[1] > .001f) {
            float e = 0, idx = 1.6f * expf(-epT * 7), env = expf(-epT * 2.6f) * tmin(1.0f, epT * 400);
            for (int i = 0; i < 3; i++) { epPh[i] += epF[i] / RATE; epPh[i] -= floor(epPh[i]); float ph = (float)epPh[i] * 2 * PI; e += sinf(ph + idx * sinf(ph)); }
            out += e * env * .07f * gain[1]; send += e * env * .05f * gain[1];
        }
        // arp: narrow pulse, filtered
        if (gain[2] > .001f) { arpPh += arpF / RATE; arpPh -= floor(arpPh); float x = arpPh < .25 ? 1.0f : -.33f; arpLP += (x - arpLP) * .25f; out += arpLP * expf(-arpT * 11) * .07f * gain[2]; }
        // lead: saw + square with delayed vibrato
        if (gain[3] > .001f && leadOn > 0) {
            vib = leadT > .12f ? sinf(leadT * 2 * PI * 5.5f) * .006f : 0.0f; leadPh += leadF * (1 + vib) / RATE; leadPh -= floor(leadPh);
            float x = (float)(leadPh * 2 - 1) * .6f + (leadPh < .5 ? .4f : -.4f); leadLP += (x - leadLP) * .22f;
            float env = tmin(1.0f, leadT * 120) * expf(-leadT * 3.2f); out += leadLP * env * .085f * gain[3];
        }
        // bass: triangle + a little square for bite
        if (gain[4] > .001f) { bassPh += bassF / RATE; bassPh -= floor(bassPh); float tri = 4 * fabsf((float)bassPh - .5f) - 1; float x = tri + (bassPh < .5 ? .15f : -.15f); out += x * expf(-bassT * 4.5f) * .2f * gain[4]; }
        // drums
        float d = gain[5];
        if (d > .001f) {
            float x = n();
            if (d > .3f) { kickPh += (42 + 150 * expf(-kickT * 32)) / RATE; out += sinf(2 * PI * (float)kickPh) * expf(-kickT * 8) * .38f * sat((d - .3f) * 2); }
            if (d > .5f) out += (x * .7f + sinf(2 * PI * 190 * snT) * .4f) * expf(-snT * 15) * .13f * sat((d - .5f) * 2);
            hatLP += (x - hatLP) * .5f; out += (x - hatLP) * expf(-hatT * (lastStep % 2 ? 90.0f : 50.0f)) * .07f * tmin(1.0f, d * 4);
        }
        mt += 1.0 / RATE;
        return out;
    }
    float reverb(float x) {
        static const int CL[4] = { 1557, 1617, 1491, 1422 }; static const int AL[2] = { 556, 441 };
        float o = 0;
        for (int i = 0; i < 4; i++) { float y = comb[i][cpos[i]]; cfil[i] += (y - cfil[i]) * .45f; comb[i][cpos[i]] = x + cfil[i] * .8f; if (++cpos[i] >= CL[i]) cpos[i] = 0; o += y; }
        o *= .25f;
        for (int i = 0; i < 2; i++) { float b = ap[i][apos[i]]; float y = -o + b; ap[i][apos[i]] = o + b * .5f; if (++apos[i] >= AL[i]) apos[i] = 0; o = y; }
        return o;
    }
    void mixInto(short* o) {
        static float m[N * 2], sendBuf[N];
        float mv = music;
        EnterCriticalSection(&cs);
        memset(m, 0, sizeof m); memset(sendBuf, 0, sizeof sendBuf);
        for (size_t k = 0; k < voices.size();) {
            Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.gl; m[i * 2 + 1] += x * v.gr; sendBuf[i] += x * (v.gl + v.gr) * .12f; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++;
        }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) {
            float x = n();
            gust += (n() * .5f + .5f - gust) * .00004f;
            sw += (wind - sw) * .0008f; float f = .01f + .05f * gust + .08f * sw; w1 += (x - w1) * f; w2 += (w1 - w2) * tmin(.9f, f * 1.8f); float ws = w2 * sw * (1.3f + .5f * gust);
            sr += (rocket - sr) * .003f; r1 += (n() - r1) * (.07f * rocketPitch); r2 += (r1 - r2) * .02f; float rk = (r1 * .7f + r2 * 2.6f + (x > .975f ? x * .6f : 0.0f)) * sr * .75f;
            swp += (warp - swp) * .001f; wph += (55 + 25 * swp) / RATE; float wpp = (float)wph * 2 * PI; float wp = (sinf(wpp) + .5f * sinf(wpp * 2.01f) + .25f * sinf(wpp * 4.03f)) * swp * .28f;
            float send = sendBuf[i];
            float mu = 0; if (mv > 0) mu = musicSample(send) * mv;
            float dL = dl[0][dpos], dR = dl[1][dpos];
            dl[0][dpos] = mu * .5f + dR * .38f; dl[1][dpos] = dL * .38f; if (++dpos >= DLEN) dpos = 0;
            float rv = reverb(send);
            m[i * 2] += ws + rk + wp + mu + dL * .3f + rv * .5f; m[i * 2 + 1] += ws * .9f + rk + wp + mu + dR * .3f + rv * .5f;
        }
        float vol = master; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * .45f); o[i] = (short)(clampf(x, -1, 1) * 30000); }
    }
    void init() {
        InitializeCriticalSection(&cs); synth(); dl[0].assign(DLEN, 0); dl[1].assign(DLEN, 0); memset(comb, 0, sizeof comb); memset(ap, 0, sizeof ap);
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
    void play(int id, float gain_ = 1, float rate = 1, float pan = 0) {
        if (!ok || id < 0 || id >= S_COUNT) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; float g = gain_ * .5f; pan = clampf(pan, -1, 1);
        v.gl = g * sqrtf(.5f * (1 - pan)) * 1.41f; v.gr = g * sqrtf(.5f * (1 + pan)) * 1.41f;
        EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs);
    }
};

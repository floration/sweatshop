// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
// Under it all: the low roar of a distant battle that swells with the fighting, and war drums that join in.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CLASH, S_ARROW, S_SLING, S_MUSKET, S_CANNON, S_RIFLE, S_MG, S_BOOM, S_BIGBOOM, S_LASER, S_ROCKET, S_PLASMA, S_RAIL, S_HORN, S_BUGLE,
    S_DRUM, S_BELL, S_PAPER, S_CLICK, S_VICTORY, S_DEFEAT, S_CAPTURE, S_THUD, S_SIREN, S_RADIO, S_CRY, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 1024, BUFS = 6;   // ~140 ms queued, so a slow frame never starves the card
    float limEnv = 0;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2];
    HANDLE ev, th; volatile bool quit; bool ok; u32 rs; float s1, s2, s3, revL[5113], revR[4441]; int rl, rr; double clock, nextBeat; int beat;
    volatile float musicOn, intensity, ambience; volatile int era;
    float drumEnv, drumF, drumPh, padPh[3], hatEnv;

    float n() { return rnd01(rs) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) snd[id][i] *= tmin(1.0f, (m - i) / 300.0f) / pk;
    }
    void synth() {
        rs = 12345; float a = 0, b = 0, c = 0; auto S = [](float f, float t) { return sinf(2 * PI * f * t); };
        make(S_CLASH, .22f, [&](float t) { return (S(2300, t) * .5f + S(3170, t) * .4f + S(4410, t) * .3f) * expf(-t * 22) + n() * expf(-t * 60) * .8f; });
        make(S_ARROW, .3f, [&](float t) { a += (n() - a) * (.05f + .3f * t); return a * sinf(PI * t / .3f) * 1.5f; }); a = 0;
        make(S_SLING, .2f, [&](float t) { return S(180 + 900 * t, t) * sinf(PI * t / .2f) * .4f + n() * .2f * sinf(PI * t / .2f); });
        make(S_MUSKET, .9f, [&](float t) { a += (n() - a) * .3f; b += (a - b) * .05f; return (a * expf(-t * 18) + b * 3 * expf(-t * 4)) + S(70, t) * expf(-t * 9) * .5f; }); a = b = 0;
        make(S_CANNON, 1.8f, [&](float t) { a += (n() - a) * .08f; b += (a - b) * .02f; return a * expf(-t * 8) * 1.2f + b * 6 * expf(-t * 1.8f) + S(42 + 30 * expf(-t * 4), t) * expf(-t * 3) * 1.4f; }); a = b = 0;
        make(S_RIFLE, .5f, [&](float t) { a += (n() - a) * .5f; b += (n() - b) * .03f; return a * expf(-t * 40) + b * 4 * expf(-t * 7) + S(110, t) * expf(-t * 20) * .4f; }); a = b = 0;
        make(S_MG, .09f, [&](float t) { a += (n() - a) * .6f; return a * expf(-t * 50) + S(150, t) * expf(-t * 40) * .5f; }); a = 0;
        make(S_BOOM, 1.6f, [&](float t) { a += (n() - a) * .1f; b += (a - b) * .03f; return a * expf(-t * 6) + b * 5 * expf(-t * 2.5f) + S(38, t) * expf(-t * 3) * 1.2f; }); a = b = 0;
        make(S_BIGBOOM, 3.2f, [&](float t) { a += (n() - a) * .05f; b += (a - b) * .015f; c += (n() - c) * .4f; return a * expf(-t * 3) * 1.4f + b * 9 * expf(-t * 1.2f) + S(30, t) * expf(-t * 1.5f) * 1.5f + c * expf(-t * 25) * .6f; }); a = b = c = 0;
        make(S_LASER, .35f, [&](float t) { return (S(1800 * expf(-t * 6) + 300, t) + .4f * S(3600 * expf(-t * 6) + 600, t)) * expf(-t * 8); });
        make(S_ROCKET, 1.2f, [&](float t) { a += (n() - a) * (.2f + .3f * sinf(t * 40)); return a * (tmin(1.0f, t * 20)) * expf(-t * 2.2f) + S(90, t) * expf(-t * 5) * .3f; }); a = 0;
        make(S_PLASMA, .7f, [&](float t) { float w = S(110 + 60 * sinf(t * 50), t); return (w * .8f + n() * .3f) * expf(-t * 5) + S(55, t) * expf(-t * 4) * .6f; });
        make(S_RAIL, .8f, [&](float t) { return (S(5200 - 4000 * t, t) * .5f + n() * .6f * expf(-t * 30)) * expf(-t * 4) + S(60, t) * expf(-t * 6) * .8f; });
        make(S_HORN, 1.7f, [&](float t) { float f = 146.8f * (t < 0.5f ? 1.0f : 1.335f); float e = tmin(1.0f, t * 8) * (t > 1.4f ? expf(-(t - 1.4f) * 10) : 1); float w = 0; for (int h = 1; h < 8; h++) w += S(f * h, t) / h * (h & 1 ? 1 : .7f); return w * e; });
        make(S_BUGLE, 1.6f, [&](float t) { const float ns[4] = { 392, 523.3f, 659.3f, 784 }; int k = tmin(3, (int)(t / 0.28f)); float u = t - k * .28f; float f = ns[k]; float e = tmin(1.0f, u * 30) * expf(-u * (k == 3 ? 1.2f : 3)); float w = 0; for (int h = 1; h < 6; h++) w += S(f * h, t) / (h * h * .6f); return w * e; });
        make(S_DRUM, .5f, [&](float t) { return S(70 + 60 * expf(-t * 20), t) * expf(-t * 7) + n() * expf(-t * 40) * .3f; });
        make(S_BELL, .9f, [&](float t) { return (S(1318, t) + .5f * S(2637, t) * expf(-t * 4) + .3f * S(3520, t) * expf(-t * 8)) * expf(-t * 4) * tmin(1.0f, t * 500); });
        make(S_PAPER, .16f, [&](float t) { a += (n() - a) * .5f; return a * sinf(PI * t / .16f) * (0.6f + 0.4f * sinf(t * 200)) + S(140, t) * expf(-t * 60) * .6f; }); a = 0;
        make(S_CLICK, .05f, [&](float t) { return S(1200, t) * expf(-t * 90) + S(300, t) * expf(-t * 120) * .5f; });
        make(S_VICTORY, 3.5f, [&](float t) { const float ns[6] = { 261.6f, 329.6f, 392, 523.3f, 392, 523.3f }; const float at[6] = { 0, .22f, .44f, .66f, 1.0f, 1.25f }; float s = 0; for (int i = 0; i < 6; i++) { float u = t - at[i]; if (u > 0) { float f = ns[i]; float w = 0; for (int h = 1; h < 6; h++) w += S(f * h, u) / (h * h * .7f); s += w * tmin(1.0f, u * 30) * expf(-u * (i == 5 ? .8f : 3)); } } return s; });
        make(S_DEFEAT, 3.5f, [&](float t) { const float ns[4] = { 220, 207.7f, 196, 164.8f }; float s = 0; for (int i = 0; i < 4; i++) { float u = t - i * .55f; if (u > 0) { float w = 0; for (int h = 1; h < 6; h++) w += S(ns[i] * h, u) / (h * h); s += w * tmin(1.0f, u * 10) * expf(-u * (i == 3 ? .7f : 2.5f)); } } return s; });
        make(S_CAPTURE, 1.1f, [&](float t) { const float ns[3] = { 523.3f, 659.3f, 784 }; float s = 0; for (int i = 0; i < 3; i++) { float u = t - i * .12f; if (u > 0) s += (S(ns[i], u) + .3f * S(ns[i] * 2, u)) * expf(-u * 4); } return s; });
        make(S_THUD, .35f, [&](float t) { a += (n() - a) * .1f; return a * expf(-t * 14) * 2 + S(55, t) * expf(-t * 12); }); a = 0;
        make(S_SIREN, 2.2f, [&](float t) { float f = 500 + 600 * t / 2.2f; return (S(f, t) + .4f * S(f * 2.01f, t)) * tmin(1.0f, t * 4) * expf(-tmax(0.0f, t - 1.9f) * 20) * .6f; });
        make(S_RADIO, .4f, [&](float t) { a += (n() - a) * .7f; return a * .4f * (sinf(t * 300) > 0) + S(1000, t) * (t < .08f) * .5f + S(1000, t) * (t > .25f && t < .32f) * .5f; }); a = 0;
        make(S_CRY, .7f, [&](float t) { float f = 300 + 80 * sinf(t * 9) - 120 * t; float w = 0; for (int h = 1; h < 7; h++) w += S(f * h, t) / h * (h == 3 || h == 4 ? 1.6f : 1); a += (n() - a) * .3f; return (w * .6f + a * .3f) * sinf(PI * t / .7f); }); a = 0;
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    // buffers finish in the order they were queued, so refill them strictly in that order
    void run() { int nb = 0; while (!quit) { WaitForSingleObject(ev, 20); while (!quit && (hdr[nb].dwFlags & WHDR_DONE)) { mixInto(buf[nb]); hdr[nb].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[nb], sizeof(WAVEHDR)); nb = (nb + 1) % BUFS; } } }
    void mixInto(short* o) {
        static float m[N * 2]; float mo = musicOn, in = intensity, amb = ambience;
        static const int PAT[3][16] = { { 1,0,0,0, 0,0,1,0, 1,0,0,0, 0,0,0,0 }, { 1,0,0,1, 0,0,1,0, 1,0,1,0, 0,1,0,0 }, { 1,0,1,1, 0,1,1,0, 1,0,1,1, 0,1,1,1 } };
        for (int i = 0; i < N; i++) {
            clock += 1.0 / RATE;
            // the battle's roar: brown noise whose loudness follows the fighting
            float x = n(); s1 += (x - s1) * 0.02f; s2 += (s1 - s2) * 0.03f; s3 += (x - s3) * 0.15f;
            float roar = (s1 * 1.8f + s3 * 0.15f * in) * (0.15f + 0.85f * amb) * (0.2f + in * 0.8f);
            float ml = roar, mr = roar * 0.92f + s2 * 0.2f * amb;
            // drums at 96 bpm, sixteenth grid, busier when the fighting is heavy
            if (mo > 0) {
                double bl = 60.0 / 96 / 4; if (clock >= nextBeat) { nextBeat += bl; beat = (beat + 1) & 15; int lvl = in > 0.6f ? 2 : in > 0.2f ? 1 : 0; if (PAT[lvl][beat]) { drumEnv = beat % 4 == 0 ? 1.0f : 0.6f; drumF = beat % 8 == 0 ? 55.0f : 82.0f; drumPh = 0; } if (lvl >= 1 && (beat & 1)) hatEnv = 0.4f; }
                drumPh += drumF * (1 + 1.5f * drumEnv) / RATE; float dr = sinf(2 * PI * drumPh) * drumEnv * 0.35f; drumEnv *= 0.99975f - 0.0003f;
                float hat = n() * hatEnv * 0.06f; hatEnv *= 0.997f;
                // a low drone in the era's mood
                static const float ROOT[9] = { 55, 61.7f, 65.4f, 55, 58.3f, 49, 55, 46.2f, 41.2f };
                float rt = ROOT[era % 9]; float pad = 0; const float iv[3] = { 1, 1.5f, 2.0f };
                for (int k = 0; k < 3; k++) { padPh[k] += rt * iv[k] / RATE; if (padPh[k] > 1) padPh[k] -= 1; float sw = padPh[k] * 2 - 1; pad += (era >= 7 ? sw : sinf(2 * PI * padPh[k])) * 0.05f; }
                pad *= 0.5f + 0.5f * sinf((float)clock * 0.3f);
                ml += (dr + hat + pad) * mo; mr += (dr + hat * 0.7f + pad) * mo;
            }
            m[i * 2] = ml; m[i * 2 + 1] = mr;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) {
            float l = m[i * 2], r = m[i * 2 + 1];
            if (!(l == l) || !(r == r) || fabsf(l) > 1e4f || fabsf(r) > 1e4f) { l = r = 0; memset(revL, 0, sizeof revL); memset(revR, 0, sizeof revR); limEnv = 0; }   // never let one bad sample poison the reverb
            float el = revL[rl], er = revR[rr]; revL[rl] = l * 0.3f + er * 0.5f; revR[rr] = r * 0.3f + el * 0.5f; rl = (rl + 1) % 5113; rr = (rr + 1) % 4441;
            l += el * 0.35f; r += er * 0.35f;
            // a smooth limiter: a wall of cannon fire gets quieter instead of breaking up
            float pk = tmax(fabsf(l), fabsf(r)); limEnv = pk > limEnv ? limEnv + (pk - limEnv) * 0.05f : limEnv * 0.99985f; float g = limEnv > 0.7f ? 0.7f / limEnv : 1.0f; l *= g; r *= g;
            l = l / (1 + fabsf(l) * 0.6f); r = r / (1 + fabsf(r) * 0.6f);
            o[i * 2] = (short)(clampf(l, -1, 1) * 30000); o[i * 2 + 1] = (short)(clampf(r, -1, 1) * 30000);
        }
    }
    void init() {
        ok = false; quit = false; s1 = s2 = s3 = 0; rl = rr = 0; clock = 0; nextBeat = 0.5; beat = 0; musicOn = 1; intensity = 0; ambience = 0; era = 0; drumEnv = 0; drumF = 60; drumPh = 0; hatEnv = 0; memset(padPh, 0, sizeof padPh);
        memset(revL, 0, sizeof revL); memset(revR, 0, sizeof revR);
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = 1, float rate = 1, float pan = 0) {
        if (!ok || !(gain >= 0.01f) || gain > 10 || id < 0 || id >= S_COUNT || !(rate > 0.05f && rate < 8)) return; if (!(pan == pan)) pan = 0;
        Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; pan = clampf(pan, -1, 1); v.l = gain * (1 - pan) * 0.6f; v.r = gain * (1 + pan) * 0.6f;
        EnterCriticalSection(&cs);
        if (voices.size() < 48) voices.push_back(v);
        else { size_t q = 0; for (size_t k = 1; k < voices.size(); k++) if (voices[k].l + voices[k].r < voices[q].l + voices[q].r) q = k; if (voices[q].l + voices[q].r < v.l + v.r) voices[q] = v; }   // steal the quietest
        LeaveCriticalSection(&cs);
    }
};

// audio.h - every sound is synthesised at startup and placed around your head by hand.
//
// The binaural renderer is the spherical-head model of Brown & Duda (1998), per voice and per ear:
//   * interaural time difference from the path around a 8.75 cm sphere (fractional delay line, smoothed every sample)
//   * head shadow: a one-pole/one-zero shelf whose high end swings from +6 dB (ear facing the sound) to -20 dB (far side)
//   * pinna: five short echoes whose delays move with elevation and azimuth, carving the notches that say up/down
//   * rear shading: sounds behind you lose some air, which is most of how ears tell front from back
// On top of that, sound walks the arena instead of going through walls (arena.h propagate): round a corner it arrives
// from the doorway, later and duller. A feedback delay network supplies the room. Firing deafens you for a moment.
#pragma once
#include "arena.h"
#include <windows.h>
#include <mmsystem.h>
#include <functional>

enum Snd { S_STEPC0, S_STEPC1, S_STEPC2, S_STEPM0, S_STEPM1, S_STEPW0, S_STEPW1, S_STEPG0, S_STEPG1, S_SHOT, S_RICO, S_WHIZ, S_DRY, S_SHELL, S_OPEN, S_CLOSE,
    S_PING, S_TOSS, S_CLACK, S_SPLOSH, S_BREATH, S_THUD, S_FAN, S_DRIP, S_TICK, S_TOCK, S_BUZZ, S_UI, S_BELL, S_WIN, S_LOSE, S_RING, S_ALARM, S_COUNT };
static const int STEP_BASE[4] = { S_STEPC0, S_STEPM0, S_STEPW0, S_STEPG0 }, STEP_VARS[4] = { 3, 2, 2, 2 };

struct Audio {
    static const int RATE = 48000, N = 480, BUFS = 4, MAXV = 56, RING = 64, NP = 5;
    enum { P_GAIN, P_DL, P_DR, P_AL, P_AR, P_LP, P_REAR, P_SEND, P_T0, P_COUNT = P_T0 + NP };
    struct Voice { int snd; double pos; float rate; bool loop, headRel, flat, fresh; vec3 at; float loud; int delay; u32 id;
        float tg[P_COUNT], cu[P_COUNT]; float ring[RING]; int w; float lp, hx[2], hy[2], rr[2]; };

    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok, offline; volatile float volume; u32 nextId, r;
    // listener (game thread writes, under the lock)
    vec3 lp_, lr, lu, lf; const Arena* ar; const float* D;
    // master bus
    volatile float deafT; float deaf, mlpL, mlpR, tinPh; float revIn;
    struct Fdn { std::vector<float> line[4]; int len[4], at[4]; float g[4], z[4]; std::vector<float> pre; int pat; } fdn;
    float roomRt, roomSize, roomWet;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        std::vector<float>& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f) * tmin(1.0f, i / 24.0f); s[i] *= e / pk; }
    }
    void makeLoop(int id, float secs, std::function<float(float)> f) { std::vector<float>& s = snd[id]; s.resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < s.size(); i++) { s[i] = f(i / (float)RATE); pk = tmax(pk, fabsf(s[i])); } for (float& x : s) x /= pk; }
    void synth() {
        r = 0xC0FFEEu; float a = 0, b = 0, c = 0, d = 0;
        auto click = [&](float t, float t0, float f, float dc) { t -= t0; return t < 0 ? 0.0f : (n() * 0.7f + sinf(2 * PI * f * t) * 0.6f + sinf(2 * PI * f * 2.76f * t) * 0.3f) * expf(-t * dc); };
        for (int k = 0; k < 3; k++) { a = b = 0; make(S_STEPC0 + k, 0.2f, [&](float t) { float x = n(); a += (x - a) * (0.2f + k * 0.06f); b += (a - b) * 0.05f; return (a - b) * (expf(-t * 48) + 0.6f * expf(-fabsf(t - 0.055f - k * 0.012f) * 85)) + x * 0.06f * expf(-t * 35); }); }
        for (int k = 0; k < 2; k++) { a = b = 0; float f1 = 360 + k * 70, f2 = 1170 + k * 130, f3 = 2630 + k * 210;
            make(S_STEPM0 + k, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.35f; b += (a - b) * 0.08f; float t2 = t - 0.06f, hit = expf(-t * 70) + (t2 > 0 ? 0.7f * expf(-t2 * 70) : 0);
                return (a - b) * hit * 1.2f + (sinf(2 * PI * f1 * t) * 0.32f * expf(-t * 13) + sinf(2 * PI * f2 * t) * 0.22f * expf(-t * 19) + sinf(2 * PI * f3 * t) * 0.14f * expf(-t * 9)) + (t2 > 0 ? sinf(2 * PI * f2 * 1.07f * t2) * 0.2f * expf(-t2 * 16) : 0); }); }
        for (int k = 0; k < 2; k++) { a = b = 0; float lo = 0, bp = 0;
            make(S_STEPW0 + k, 0.4f, [&](float t) { float x = n(), fc = 600 + 2600 * tmin(1.0f, t * 7) + k * 300, f = 2 * sinf(PI * fc / RATE); lo += f * bp; bp += f * (x - lo - 0.35f * bp);
                float env = tmin(1.0f, t * 160) * expf(-t * 11), bub = 0; for (int j = 0; j < 3; j++) { float tj = t - 0.05f - j * 0.045f - k * 0.02f; if (tj > 0) bub += sinf(2 * PI * (420 + j * 230 + 2600 * tj) * tj) * expf(-tj * 60) * 0.5f; }
                return bp * env + bub; }); }
        for (int k = 0; k < 2; k++) { a = b = 0; float hp = 0;
            make(S_STEPG0 + k, 0.3f, [&](float t) { float dens = expf(-t * 18) * 0.25f + 0.02f * expf(-fabsf(t - 0.07f) * 40), imp = rnd01(r) < dens ? n() : 0; a += (imp - a) * 0.6f; hp = a - b; b += (a - b) * 0.1f;
                float tk = 0; static const float TF[3] = { 3200, 4550, 6120 }; for (int j = 0; j < 3; j++) { float tj = t - 0.01f - j * 0.03f - k * 0.015f; if (tj > 0) tk += sinf(2 * PI * TF[j] * (1 + k * .07f) * tj) * expf(-tj * 45) * 0.25f; } return hp * 2.2f + tk + n() * 0.05f * expf(-t * 25); }); }
        a = b = c = 0; make(S_SHOT, 1.6f, [&](float t) { float x = n(); a += (x - a) * 0.72f; b += (x - b) * (0.05f + 0.35f * expf(-t * 28)); c += (x - c) * 0.018f; return a * expf(-t * 90) * 1.5f + b * expf(-t * 16) * 1.6f + c * expf(-t * 4) * 2.2f + sinf(2 * PI * 72 * t) * expf(-t * 22) * 0.9f; });
        a = b = 0; make(S_RICO, 0.8f, [&](float t) { float x = n(); a += (x - a) * 0.5f; float ph = 3400 * t - 2100 * t * t; return (x - a) * expf(-t * 70) * 1.3f + sinf(2 * PI * ph) * 0.45f * tmin(1.0f, t * 60) * expf(-t * 5.5f) + click(t, 0, 900, 50) * 0.5f; });
        a = 0; make(S_WHIZ, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return (x - a) * expf(-t * 150) * 2.2f + a * expf(-t * 25) * 0.6f + sinf(2 * PI * (2400 * t - 2000 * t * t)) * 0.3f * expf(-t * 18); });
        make(S_DRY, 0.08f, [&](float t) { return click(t, 0, 2700, 160); });
        make(S_SHELL, 0.16f, [&](float t) { return click(t, 0, 2300, 95) + click(t, .05f, 3300, 120) * 0.7f; });
        make(S_OPEN, 0.4f, [&](float t) { float s = click(t, 0, 1500, 70); for (int i = 0; i < 6; i++) s += click(t, .1f + i * .035f, 3800, 200) * 0.35f; return s; });
        make(S_CLOSE, 0.25f, [&](float t) { return click(t, 0, 1900, 80) * 1.2f + click(t, .03f, 1100, 60) * 0.6f; });
        make(S_PING, 1.1f, [&](float t) { float ph = 1250 * t + 160 * t * t, env = tmin(1.0f, t * 300) * expf(-t * 4.2f) * (1 + 0.15f * sinf(2 * PI * 9 * t)); return (sinf(2 * PI * ph) + 0.35f * sinf(2 * PI * ph * 2.01f) + 0.12f * sinf(2 * PI * ph * 3.03f)) * env; });
        a = b = 0; make(S_TOSS, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.15f; b += (a - b) * 0.15f; return (a - b) * sinf(PI * t / 0.3f); });
        make(S_CLACK, 0.3f, [&](float t) { return click(t, 0, 2900, 110) + click(t, 0, 1200, 60) * 0.7f + sinf(2 * PI * 240 * t) * expf(-t * 50) * 0.6f + click(t, 0.06f, 3300, 140) * 0.35f; });
        a = 0; make(S_SPLOSH, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.25f; return sinf(2 * PI * (260 + 900 * t) * t) * expf(-t * 18) + a * expf(-t * 14) * 0.9f; });
        a = b = 0; { float lo = 0, bp = 0; make(S_BREATH, 1.4f, [&](float t) { float x = n(), fc = t < 0.6f ? 1500.0f : 750.0f, f = 2 * sinf(PI * fc / RATE); lo += f * bp; bp += f * (x - lo - 0.5f * bp);
            float env = t < 0.55f ? sinf(PI * t / 0.55f) * 0.55f : t > 0.65f && t < 1.35f ? sinf(PI * (t - 0.65f) / 0.7f) : 0; return bp * env; }); }
        a = b = 0; make(S_THUD, 0.8f, [&](float t) { a += (n() - a) * 0.05f; float t2 = t - 0.22f; return a * expf(-t * 14) * 4 + sinf(2 * PI * 58 * t) * expf(-t * 20) + (t2 > 0 ? a * expf(-t2 * 18) * 2.5f + click(t, .22f, 700, 40) * 0.4f : 0); });
        a = b = c = 0; makeLoop(S_FAN, 2.0f, [&](float t) { float x = n(); a += (x - a) * 0.03f; b += (x - b) * 0.2f; float blade = 0.5f + 0.5f * sinf(2 * PI * 6.5f * t); return (sinf(2 * PI * 50 * t) * 0.5f + sinf(2 * PI * 100 * t) * 0.3f + sinf(2 * PI * 150 * t) * 0.12f) + a * 3 * (0.4f + 0.6f * blade) + (b - a) * 0.15f * blade * blade; });
        make(S_DRIP, 0.25f, [&](float t) { return sinf(2 * PI * (900 * t + 2600 * t * t)) * expf(-t * 30) + click(t, 0, 4000, 300) * 0.2f; });
        make(S_TICK, 0.06f, [&](float t) { return click(t, 0, 2500, 180); }); make(S_TOCK, 0.07f, [&](float t) { return click(t, 0, 1750, 150); });
        a = 0; makeLoop(S_BUZZ, 1.0f, [&](float t) { float ph = t * 100, saw = (ph - floorf(ph)) * 2 - 1; a += (saw - a) * 0.3f; float crk = rnd01(r) < 0.0015f ? n() * 3 : 0; return a * (0.75f + 0.25f * sinf(2 * PI * 3 * t)) + sinf(2 * PI * 120 * t) * 0.3f + crk; });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 520 * t) * expf(-t * 60); });
        make(S_BELL, 2.5f, [&](float t) { static const float P[5] = { 1, 2.32f, 2.98f, 4.16f, 5.43f }; float s = 0; for (int i = 0; i < 5; i++) s += sinf(2 * PI * 220 * P[i] * t) * expf(-t * (1.2f + i * 0.9f)) / (1 + i * 0.5f); return s * tmin(1.0f, t * 400); });
        make(S_WIN, 1.6f, [&](float t) { float s = 0; static const float F[3] = { 261.6f, 329.6f, 392 }; for (int i = 0; i < 3; i++) { float ti = t - i * 0.09f; if (ti > 0) s += sinf(2 * PI * F[i] * ti) * expf(-ti * 2.5f); } return s; });
        make(S_LOSE, 1.8f, [&](float t) { float s = 0; static const float F[3] = { 220, 207.7f, 155.6f }; for (int i = 0; i < 3; i++) { float ti = t - i * 0.14f; if (ti > 0) s += sinf(2 * PI * F[i] * ti) * expf(-ti * 2.0f); } return s; });
        make(S_RING, 3.0f, [&](float t) { return sinf(2 * PI * 5800 * t) * tmin(1.0f, t * 20) * expf(-t * 1.3f); });
        make(S_ALARM, 0.9f, [&](float t) { float f = fmodf(t, 0.3f) < 0.15f ? 660.0f : 495.0f; return (sinf(2 * PI * f * t) + 0.3f * sinf(2 * PI * f * 3 * t)) * tmin(1.0f, t * 100) * (t < 0.85f ? 1.0f : 0.0f); });
    }

    void setRoom(float rt60, float size, float wet) {
        EnterCriticalSection(&cs); roomRt = rt60; roomSize = size; roomWet = wet; static const int L[4] = { 1433, 1601, 1867, 2053 };
        for (int i = 0; i < 4; i++) { fdn.len[i] = (int)(L[i] * size); fdn.line[i].assign(fdn.len[i] + 1, 0.0f); fdn.at[i] = 0; fdn.z[i] = 0; fdn.g[i] = powf(10.0f, -3.0f * fdn.len[i] / (RATE * rt60)); }
        fdn.pre.assign((size_t)(0.018f * RATE * size), 0.0f); fdn.pat = 0; LeaveCriticalSection(&cs);
    }

    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { static float m[N * 2]; while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixBlock(m); float vol = volume; for (int k = 0; k < N * 2; k++) { float x = m[k] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; buf[i][k] = (short)(clampf(x, -1, 1) * 32000); } hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    inline float tap(const Voice& v, float back) const { float p = (float)v.w - back; int i = (int)floorf(p); float f = p - i; return v.ring[i & (RING - 1)] * (1 - f) + v.ring[(i + 1) & (RING - 1)] * f; }
    // One block of stereo, interleaved, unclipped.
    void mixBlock(float* o) {
        static float world[N * 2], ui[N * 2]; memset(world, 0, sizeof world); memset(ui, 0, sizeof ui); static float rin[N]; memset(rin, 0, sizeof rin);
        static const float RHO[NP] = { 0.5f, -1.0f, 0.5f, -0.25f, 0.25f };
        const float w0 = 343.0f / 0.0875f, K = 2.0f * RATE, A1 = (2 * w0 - K) / (2 * w0 + K), kRear = 1 - expf(-2 * PI * 2200.0f / RATE);
        EnterCriticalSection(&cs);
        for (size_t vi = 0; vi < voices.size();) {
            Voice& v = voices[vi]; const std::vector<float>& s = snd[v.snd]; size_t n = s.size(); bool done = false;
            if (v.flat) { for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= n) { if (v.loop) { v.pos -= (double)(n - 1); p = (size_t)v.pos; } else { done = true; break; } } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * v.loud; ui[i * 2] += x; ui[i * 2 + 1] += x; v.pos += v.rate; } }
            else {
                if (v.fresh) { memcpy(v.cu, v.tg, sizeof v.cu); v.fresh = false; }
                float inc[P_COUNT]; for (int k = 0; k < P_COUNT; k++) inc[k] = (v.tg[k] - v.cu[k]) / N; float c[P_COUNT]; memcpy(c, v.cu, sizeof c);
                for (int i = 0; i < N; i++) {
                    for (int k = 0; k < P_COUNT; k++) c[k] += inc[k];
                    float x = 0; if (v.delay > 0) v.delay--; else if (!done) { size_t p = (size_t)v.pos; if (p + 1 >= n) { if (v.loop) { v.pos -= (double)(n - 1); p = (size_t)v.pos; } else done = true; } if (!done) { float fr = (float)(v.pos - p); x = s[p] + (s[p + 1] - s[p]) * fr; v.pos += v.rate; } }
                    v.lp += (x - v.lp) * c[P_LP]; v.ring[v.w & (RING - 1)] = v.lp * c[P_GAIN]; rin[i] += v.lp * c[P_SEND];
                    for (int e = 0; e < 2; e++) {
                        float dl = c[P_DL + e], y = tap(v, dl), pin = 0; for (int k = 0; k < NP; k++) pin += RHO[k] * tap(v, dl + c[P_T0 + k]); y += pin * 0.55f;
                        float al = c[P_AL + e], b0 = (2 * w0 + al * K) / (2 * w0 + K), b1 = (2 * w0 - al * K) / (2 * w0 + K), out = b0 * y + b1 * v.hx[e] - A1 * v.hy[e]; v.hx[e] = y; v.hy[e] = out;
                        v.rr[e] += (out - v.rr[e]) * kRear; out += (v.rr[e] - out) * c[P_REAR] * 0.75f; world[i * 2 + e] += out;
                    }
                    v.w++;
                }
                memcpy(v.cu, c, sizeof c);   // a voice that ran out mid-block has already played its delay-line tail out on zeros
            }
            if (done) { voices[vi] = voices.back(); voices.pop_back(); } else vi++;
        }
        // room
        Fdn& f = fdn; float wet = roomWet;
        if (!f.pre.empty()) for (int i = 0; i < N; i++) {
            float xin = f.pre[f.pat]; f.pre[f.pat] = rin[i]; f.pat = (f.pat + 1) % (int)f.pre.size(); float y[4];
            for (int k = 0; k < 4; k++) { float z = f.line[k][f.at[k]]; f.z[k] += (z - f.z[k]) * 0.42f; y[k] = f.z[k]; }
            float h0 = (y[0] + y[1] + y[2] + y[3]) * .5f, h1 = (y[0] - y[1] + y[2] - y[3]) * .5f, h2 = (y[0] + y[1] - y[2] - y[3]) * .5f, h3 = (y[0] - y[1] - y[2] + y[3]) * .5f, h[4] = { h0, h1, h2, h3 };
            static const float SG[4] = { 1, -1, 1, 1 }; for (int k = 0; k < 4; k++) { f.line[k][f.at[k]] = xin * SG[k] * 0.5f + h[k] * f.g[k]; f.at[k] = (f.at[k] + 1) % f.len[k]; }
            world[i * 2] += (y[0] + y[2] * 0.6f) * wet * 1.6f; world[i * 2 + 1] += (y[1] + y[3] * 0.6f) * wet * 1.6f;
        }
        LeaveCriticalSection(&cs);
        // firing a gun next to your own head: everything goes dull and a whine sits on top
        float target = deafT; for (int i = 0; i < N; i++) {
            deaf += (target - deaf) * (target > deaf ? 0.02f : 0.00004f); float fc = 18000 * powf(1 - deaf * 0.95f, 2.2f) + 350, k = 1 - expf(-2 * PI * fc / RATE), gl = 1 - 0.6f * deaf;
            mlpL += (world[i * 2] - mlpL) * k; mlpR += (world[i * 2 + 1] - mlpR) * k; tinPh += 5800.0f / RATE; if (tinPh > 1) tinPh -= 1; float tin = sinf(2 * PI * tinPh) * 0.035f * deaf * deaf;
            o[i * 2] = mlpL * gl + tin + ui[i * 2]; o[i * 2 + 1] = mlpR * gl + tin * 0.9f + ui[i * 2 + 1];
        }
        deafT = deafT * 0.985f;
    }

    void init(float vol, bool dev_ = true) {
        ok = false; offline = !dev_; volume = vol; quit = false; nextId = 1; ar = 0; D = 0; lp_ = V(0, 1.6f, 0); lr = V(1, 0, 0); lu = V(0, 1, 0); lf = V(0, 0, -1); deaf = deafT = 0; mlpL = mlpR = tinPh = 0;
        InitializeCriticalSection(&cs); synth(); setRoom(1.0f, 1.0f, 0.3f); if (!dev_) return;
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on, %d Hz, %d-sample blocks", RATE, N);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    bool live() const { return ok || offline; }

    // Where a voice should sit right now. Called with the lock held.
    void params(Voice& v) {
        vec3 rel; float dist, occl = 0;
        if (v.headRel) { rel = v.at; dist = len(rel); }
        else { vec3 apos = v.at; dist = len(v.at - lp_); if (ar && D) { Prop p = ar->propagate(lp_, D, v.at); apos = p.pos; dist = p.dist; occl = p.occl; } vec3 d = apos - lp_; rel = V(dot(d, lr), dot(d, lu), dot(d, lf)); }
        float rl = len(rel); vec3 u = rl > 1e-4f ? rel * (1 / rl) : V(0, 0, 1);
        const float a = 0.0875f, c = 343.0f; auto T = [&](float th) { return th < PI / 2 ? -(a / c) * cosf(th) : (a / c) * (th - PI / 2); };
        float thR = acosf(clampf(u.x, -1, 1)), thL = acosf(clampf(-u.x, -1, 1));
        v.tg[P_GAIN] = v.loud / tmax(dist, 0.6f) * (1 - 0.6f * occl);
        v.tg[P_DR] = (T(thR) + a / c) * RATE; v.tg[P_DL] = (T(thL) + a / c) * RATE;
        v.tg[P_AR] = 1.05f + 0.95f * cosf(thR * (180.0f / 150.0f)); v.tg[P_AL] = 1.05f + 0.95f * cosf(thL * (180.0f / 150.0f));
        float az = atan2f(u.x, u.z), azF = fabsf(az) > PI / 2 ? (az > 0 ? PI - az : -PI - az) : az, el = asinf(clampf(u.y, -1, 1));
        static const float PA[NP] = { 1, 5, 5, 5, 5 }, PB[NP] = { 2, 4, 7, 11, 13 }, PD[NP] = { 1, .5f, .5f, .5f, .5f };
        for (int k = 0; k < NP; k++) v.tg[P_T0 + k] = (PA[k] * cosf(azF / 2) * sinf(PD[k] * (PI / 2 - el)) + PB[k]) * (RATE / 44100.0f);
        v.tg[P_REAR] = clampf(-u.z * 1.2f, 0, 1);
        float fc = tmax(260.0f, 17000.0f / (1 + dist * 0.012f) * (1 - 0.88f * occl)); v.tg[P_LP] = 1 - expf(-2 * PI * fc / RATE);
        v.tg[P_SEND] = v.headRel ? 0.05f * v.loud : (0.05f + 0.35f * occl) * v.loud / tmax(1.0f, sqrtf(dist));
    }
    u32 play(int s, vec3 at, float loud, bool headRel = false, float rate = 1, bool loop = false, bool flat = false, bool travel = true) {
        if (!live() || loud < 1e-4f) return 0; Voice v; memset(&v, 0, sizeof v); v.snd = s; v.rate = rate; v.loop = loop; v.headRel = headRel; v.flat = flat; v.at = at; v.loud = loud; v.fresh = true;
        EnterCriticalSection(&cs);
        if (!flat) { params(v); if (travel && !headRel) v.delay = (int)(len(at - lp_) / 343.0f * RATE); }
        if (voices.size() >= MAXV) {   // drop the quietest
            size_t q = 0; float qg = 1e9f; for (size_t i = 0; i < voices.size(); i++) { float g = voices[i].flat ? 1e8f : voices[i].tg[P_GAIN]; if (g < qg) { qg = g; q = i; } }
            if (flat || v.tg[P_GAIN] > qg) { voices[q] = voices.back(); voices.pop_back(); } else { LeaveCriticalSection(&cs); return 0; }
        }
        v.id = nextId++; voices.push_back(v); u32 id = v.id; LeaveCriticalSection(&cs); return id;
    }
    void ui(int s, float g, float rate = 1) { play(s, V(0, 0, 0), g, false, rate, false, true); }
    void stop(u32 id) { EnterCriticalSection(&cs); for (size_t i = 0; i < voices.size(); i++) if (voices[i].id == id) { voices[i] = voices.back(); voices.pop_back(); break; } LeaveCriticalSection(&cs); }
    void stopAll() { EnterCriticalSection(&cs); voices.clear(); for (int k = 0; k < 4; k++) { std::fill(fdn.line[k].begin(), fdn.line[k].end(), 0.0f); fdn.z[k] = 0; } std::fill(fdn.pre.begin(), fdn.pre.end(), 0.0f); deafT = 0; LeaveCriticalSection(&cs); }
    void setGain(u32 id, float loud) { EnterCriticalSection(&cs); for (size_t i = 0; i < voices.size(); i++) if (voices[i].id == id) voices[i].loud = loud; LeaveCriticalSection(&cs); }
    // The listener moved: re-place every voice. D is the walking-distance field from the listener's cell.
    void listen(vec3 pos, float yaw, float pitch, const Arena* a, const float* d) {
        EnterCriticalSection(&cs); lp_ = pos; lf = dirFrom(yaw, pitch); lr = rightOf(yaw); lu = cross(lr, lf); ar = a; D = d;
        for (size_t i = 0; i < voices.size(); i++) if (!voices[i].flat) params(voices[i]); LeaveCriticalSection(&cs);
    }
    void deafen(float amount) { if (amount > deafT) deafT = amount; }
};

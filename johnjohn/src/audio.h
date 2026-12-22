// audio.h - every sound is synthesised at startup and mixed by hand into waveOut.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_BEAT, S_SQUELCH, S_BREAK, S_PLACE, S_POP, S_CHEW, S_BIRTH, S_CRAFT, S_STEP, S_SPLASH, S_UI, S_GURGLE, S_DENY, S_WIN,
    S_BUZZ, S_BITE, S_HURT, S_EAT, S_CHITTER, S_ROAR, S_SIZZLE, S_RUMBLE, S_DRIP, S_HIT, S_DIE, S_LEVEL, S_OBJ, S_SWING, S_VOMIT, S_MOAN, S_SLURP, S_BURP, S_CRACK, S_SWALLOW, S_SHRIEK, S_STOMP, S_SQUEEZE, S_CHOIR, S_WHISPER, S_TEAR, S_SKY, S_SUPPER, S_LAUGH, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false;
    u32 r = 4242; float d1 = 0, d2 = 0, dph = 0; volatile float drone = 1, under = 0, rainV = 0; float r1 = 0, r2 = 0;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) {
        snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE);
        float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; }
    }
    void synth() {
        float a = 0, b = 0, c = 0;
        make(S_BEAT, 0.7f, [&](float t) {   // lub-dub
            auto thump = [&](float t0, float f, float g) { float u = t - t0; if (u < 0) return 0.0f; return sinf(2 * PI * f * u * (1 - u * 0.6f)) * expf(-u * 16) * g * tmin(1.0f, u * 300); };
            a += (n() - a) * 0.02f; return thump(0, 52, 1.0f) + thump(0.24f, 44, 0.7f) + a * expf(-t * 8) * 0.8f; });
        a = b = 0; make(S_SQUELCH, 0.25f, [&](float t) { float x = n(); a += (x - a) * (0.08f + 0.2f * sinf(t * 90)); b += (a - b) * 0.1f; return (a - b * 0.5f) * expf(-t * 14) + sinf(2 * PI * (180 - 400 * t) * t) * expf(-t * 25) * 0.4f; });
        a = b = 0; make(S_BREAK, 0.45f, [&](float t) { float x = n(); a += (x - a) * 0.15f; b += (x - b) * 0.03f; return a * expf(-t * 12) * 1.2f + b * expf(-t * 6) * 2.5f + sinf(2 * PI * 90 * t * (1 - t)) * expf(-t * 14) * 0.6f; });
        a = 0; make(S_PLACE, 0.2f, [&](float t) { a += (n() - a) * 0.1f; return a * expf(-t * 30) * 2 + sinf(2 * PI * 120 * t) * expf(-t * 35); });
        make(S_POP, 0.12f, [&](float t) { return sinf(2 * PI * (500 + 1600 * t) * t) * expf(-t * 40); });
        a = b = 0; make(S_CHEW, 0.18f, [&](float t) { float x = n(); a += (x - a) * 0.3f; b *= 0.995f; if (rnd01(r) < 0.003f) b = 1; return (x - a) * 0.5f * expf(-t * 20) + a * b * 0.8f + sinf(2 * PI * 140 * t) * expf(-t * 30) * 0.5f; });
        a = b = 0; make(S_BIRTH, 1.6f, [&](float t) { float x = n(); a += (x - a) * (0.02f + 0.05f * sinf(t * 7)); b += (a - b) * 0.05f; float gl = sinf(2 * PI * (90 + 60 * sinf(t * 9)) * t); return (a * 3 + gl * 0.5f) * sinf(PI * t / 1.6f) + b * 2; });
        make(S_CRAFT, 0.5f, [&](float t) { a += (n() - a) * 0.05f; return (sinf(2 * PI * 330 * t) * 0.4f + sinf(2 * PI * 495 * t) * 0.3f) * expf(-t * 7) + a * expf(-t * 10) * 2; });
        a = b = 0; make(S_STEP, 0.16f, [&](float t) { float x = n(); a += (x - a) * 0.12f; b += (a - b) * 0.05f; return (a - b) * expf(-t * 30) + sinf(2 * PI * 70 * t) * expf(-t * 40) * 0.3f + (t > 0.05f ? (x - a) * 0.18f * sinf(2 * PI * 45 * t) * expf(-(t - 0.05f) * 28) : 0); });
        a = b = 0; make(S_SPLASH, 0.6f, [&](float t) { float x = n(); a += (x - a) * 0.4f; b += (x - b) * 0.05f; return (x - a) * expf(-t * 8) * 0.8f + b * expf(-t * 5) * 2; });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 520 * t) * expf(-t * 60); });
        a = b = 0; make(S_GURGLE, 0.9f, [&](float t) { float x = n(); a += (x - a) * 0.03f; float bub = sinf(2 * PI * (200 + 150 * sinf(t * 23)) * t) * (sinf(t * 31) > 0.3f ? 1 : 0); return a * 3 + bub * 0.3f; });
        make(S_DENY, 0.2f, [&](float t) { return sinf(2 * PI * 110 * t) * (sinf(2 * PI * 9 * t) > 0 ? 1 : 0.4f) * expf(-t * 8); });
        make(S_BUZZ, 1.2f, [&](float t) { float f = 190 + 25 * sinf(t * 13) + 15 * sinf(t * 37); float ph = fmodf(f * t, 1.0f); return (ph < 0.5f ? 1.0f : -1.0f) * (0.5f + 0.5f * sinf(t * 2.6f)) * sinf(PI * t / 1.2f) * 0.5f; });
        a = b = 0; make(S_BITE, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.5f; return (x - a) * expf(-t * 35) * 1.5f + sinf(2 * PI * 160 * t) * expf(-t * 30) + (t > 0.08f ? n() * expf(-(t - 0.08f) * 20) * 0.6f : 0); });
        a = 0; make(S_HURT, 0.45f, [&](float t) { a += (n() - a) * 0.1f; return sinf(2 * PI * (150 - 60 * t) * t + sinf(t * 60) * 2) * expf(-t * 6) * 0.8f + a * expf(-t * 10) * 2; });
        a = b = 0; make(S_EAT, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.25f; float ch = fmodf(t, 0.16f) < 0.05f ? 1.0f : 0.25f; return (x - a) * ch * expf(-t * 3) + a * ch * 1.5f * expf(-t * 4); });
        a = 0; make(S_CHITTER, 0.4f, [&](float t) { float c = sinf(2 * PI * 38 * t) > 0.6f ? 1.0f : 0.0f; a += (n() - a) * 0.7f; return (n() - a) * c * expf(-t * 4); });
        a = b = 0; make(S_ROAR, 1.6f, [&](float t) { float x = n(); a += (x - a) * 0.06f; b += (x - b) * 0.3f; float f = 70 + 30 * sinf(t * 5); return (a * 3 + b * 0.4f) * sinf(PI * t / 1.6f) * (1 + 0.5f * sinf(2 * PI * f * t)); });
        a = b = 0; make(S_SIZZLE, 0.6f, [&](float t) { float x = n(); a += (x - a) * 0.7f; b *= 0.99f; if (rnd01(r) < 0.004f) b = 1; return (x - a) * (0.4f + b) * sinf(PI * t / 0.6f); });
        a = b = 0; make(S_RUMBLE, 3.0f, [&](float t) { float x = n(); a += (x - a) * 0.008f; b += (a - b) * 0.02f; return b * 12 * sinf(PI * t / 3.0f) * (0.7f + 0.3f * sinf(t * 17)); });
        make(S_DRIP, 0.15f, [&](float t) { return sinf(2 * PI * (900 - 2500 * t) * t) * expf(-t * 30) + n() * expf(-t * 80) * 0.3f; });
        a = 0; make(S_HIT, 0.25f, [&](float t) { a += (n() - a) * 0.2f; return a * expf(-t * 25) * 2 + sinf(2 * PI * 90 * t) * expf(-t * 25); });
        a = b = 0; make(S_DIE, 1.0f, [&](float t) { float x = n(); a += (x - a) * 0.08f; b += (x - b) * 0.02f; return a * expf(-t * 5) * 1.5f + b * expf(-t * 3) * 3 + sinf(2 * PI * (120 - 80 * t) * t) * expf(-t * 4) * 0.5f; });
        make(S_LEVEL, 0.9f, [&](float t) { float f = t < 0.15f ? 330 : (t < 0.3f ? 415 : 495); return sinf(2 * PI * f * t) * expf(-fmodf(t, 0.15f) * 8) * 0.5f + sinf(2 * PI * 60 * t) * expf(-t * 3) * 0.3f; });
        make(S_OBJ, 1.4f, [&](float t) { return (sinf(2 * PI * 196 * t) + sinf(2 * PI * 294 * t) * 0.6f + sinf(2 * PI * 392 * t) * 0.3f) * expf(-t * 2.5f) * tmin(1.0f, t * 30); });
        a = 0; make(S_SWING, 0.2f, [&](float t) { float x = n(); a += (x - a) * (0.05f + t); return a * sinf(PI * t / 0.2f) * 2; });
        a = b = c = 0; make(S_VOMIT, 1.5f, [&](float t) {   // a retch, then the splatter
            float x = n(); a += (x - a) * (0.10f + 0.06f * sinf(t * 41)); b += (x - b) * 0.45f; c += (95 + 35 * sinf(t * 6) - 30 * t) / RATE; float ph = c - floorf(c); float throat = (ph < 0.3f ? 1.0f : -0.4f) * (0.6f + 0.4f * sinf(2 * PI * 27 * t));
            float e = t < 0.35f ? sinf(PI * t / 0.35f) : 0; return throat * e * 0.8f + (t > 0.3f ? (a * 2.2f + (x - b) * 0.35f * (rnd01(r) < 0.3f ? 1.0f : 0.3f)) * expf(-(t - 0.3f) * 2.4f) + throat * 0.25f * expf(-(t - 0.3f) * 4) : 0); });
        a = b = c = 0; make(S_MOAN, 1.9f, [&](float t) {   // something with no jaw trying to talk
            float f = 88 + 26 * sinf(t * 2.1f) + 5 * sinf(t * 31); c += f / RATE; float ph = c - floorf(c), saw = 1 - 2 * ph; a += (saw - a) * (0.05f + 0.03f * sinf(t * 3.3f)); b += (n() - b) * 0.05f; return (a * 1.4f + b * (0.8f + 0.6f * sinf(t * 47))) * sinf(PI * t / 1.9f); });
        a = b = 0; make(S_SLURP, 0.55f, [&](float t) { float x = n(); float k = 0.05f + 0.5f * t; a += (x - a) * k; b += (a - b) * k * 0.6f; return (a - b) * 3 * sinf(PI * t / 0.55f) * (0.5f + 0.5f * sinf(2 * PI * (34 + 50 * t) * t)) + sinf(2 * PI * (240 + 700 * t) * t) * 0.15f * sinf(PI * t / 0.55f); });
        a = c = 0; make(S_BURP, 0.8f, [&](float t) { c += (72 - 26 * t + 6 * sinf(t * 60)) / RATE; float ph = c - floorf(c); a += ((ph < 0.25f ? 1.0f : -0.33f) - a) * 0.12f; return a * (0.7f + 0.3f * n()) * tmin(1.0f, t * 30) * expf(-t * 2.2f); });
        a = 0; make(S_CRACK, 0.3f, [&](float t) { float s = 0; float at[4] = { 0, 0.03f, 0.05f, 0.11f }; for (int i = 0; i < 4; i++) { float u = t - at[i]; if (u > 0) s += n() * expf(-u * 160) + sinf(2 * PI * (900 - i * 140) * u) * expf(-u * 90) * 0.5f; } a += (n() - a) * 0.1f; return s + a * expf(-t * 14) * 1.2f; });
        a = b = 0; make(S_SWALLOW, 1.1f, [&](float t) {   // a throat closing behind something big
            float x = n(), e = sinf(PI * t / 1.1f); a += (x - a) * (0.03f + 0.10f * t); b += (a - b) * 0.04f; return (a - b) * 4 * e * (0.6f + 0.4f * sinf(2 * PI * 19 * t)) + sinf(2 * PI * (130 - 70 * t) * t) * 0.5f * e + (t > 0.7f ? sinf(2 * PI * (260 + 900 * (t - 0.7f)) * t) * expf(-(t - 0.7f) * 18) * 0.5f : 0); });
        a = b = c = 0; make(S_SHRIEK, 1.7f, [&](float t) {   // the Mother
            float f = 330 + 240 * sinf(t * 1.9f) + 45 * sinf(t * 71) + 25 * sinf(t * 113); c += f / RATE; float ph = c - floorf(c); a += (n() - a) * 0.5f; b += ((1 - 2 * ph) - b) * 0.35f; return (b * 0.8f + a * 0.5f + sinf(2 * PI * c * 1.51f) * 0.4f) * tmin(1.0f, t * 12) * expf(-t * 1.5f); });
        a = b = 0; make(S_STOMP, 1.8f, [&](float t) { float x = n(); a += (x - a) * 0.012f; b += (x - b) * 0.12f; return sinf(2 * PI * (44 - 12 * t) * t) * expf(-t * 4) * 1.2f + a * 7 * expf(-t * 2.5f) + b * 0.7f * expf(-t * 7); });
        a = b = 0; make(S_SQUEEZE, 1.2f, [&](float t) {   // skin creaking, then the pop and what comes after it
            float x = n(); a += (x - a) * 0.3f; b += (x - b) * 0.08f; float cr = t < 0.6f ? (x - a) * (sinf(2 * PI * (30 + 60 * t) * t) > 0.7f ? 0.5f : 0.05f) * (t / 0.6f) : 0, u = t - 0.6f; return cr + (u > 0 ? sinf(2 * PI * (420 + 1500 * u) * u) * expf(-u * 45) + b * 3 * expf(-u * 6) * (0.6f + 0.4f * sinf(u * 90)) : 0); });
        { static const float f0[5] = { 146, 155, 219, 233, 311 }; float ph[5] = { 0 }, wt[5][8]; for (int v = 0; v < 5; v++) for (int h = 0; h < 8; h++) { float f = f0[v] * (h + 1), p = (f - 640) / 230, q = (f - 1120) / 260; wt[v][h] = expf(-p * p) + 0.6f * expf(-q * q) + 0.12f / (h + 1); }
          make(S_CHOIR, 3.4f, [&](float t) {   // many mouths holding a chord that does not fit together
            float s = 0; for (int v = 0; v < 5; v++) { ph[v] += f0[v] * (1 + 0.012f * sinf(t * (4.6f + v * 0.7f) + v) - 0.03f * t * (v & 1)) / RATE; for (int h = 0; h < 8; h++) s += sinf(2 * PI * ph[v] * (h + 1)) * wt[v][h] * (0.7f + 0.3f * sinf(t * 2 + v * 2)); } return (s + n() * 0.25f) * sinf(PI * t / 3.4f); }); }
        a = b = 0; make(S_WHISPER, 1.5f, [&](float t) {   // it knows your name
            float x = n(), sy = powf(fabsf(sinf(t * 11 + sinf(t * 4.3f) * 2)), 1.5f); a += (x - a) * (0.35f + 0.25f * sinf(t * 17)); b += (a - b) * 0.10f; return (a - b) * sy * sinf(PI * t / 1.5f); });
        a = b = 0; make(S_TEAR, 0.7f, [&](float t) {   // wet membrane giving way
            float x = n(); a += (x - a) * 0.45f; b += (x - b) * 0.06f; float rip = fmodf(t * (30 + 70 * t), 1.0f) < 0.3f ? 1.0f : 0.12f; return ((x - a) * rip * 0.8f + b * 2.2f) * sinf(PI * tmin(1.0f, t / 0.7f)); });
        { float p1 = 0, p2 = 0, lp = 0; make(S_SKY, 5.0f, [&](float t) {   // something the size of the sky, opening
            float f = 38 + 26 * sinf(t * 0.9f) + 5 * sinf(t * 7); p1 += f / RATE; p2 += f * 2.76f / RATE; float s = tanhf(3 * sinf(2 * PI * p1 + 2.2f * sinf(2 * PI * p2))); lp += (s + n() * 0.5f - lp) * (0.03f + 0.05f * sinf(PI * t / 5)); return lp * 2.4f * sinf(PI * t / 5); }); }
        a = b = 0; make(S_SUPPER, 1.6f, [&](float t) {   // a fork on a plate, and chewing
            float x = n(); a += (x - a) * 0.25f; b += (a - b) * 0.08f; float ch = powf(fabsf(sinf(t * 8.5f)), 6) * (a - b) * 1.6f, sc = t > 0.3f && t < 0.75f ? (sinf(2 * PI * t * (2900 + 300 * sinf(t * 31))) + 0.6f * sinf(2 * PI * t * 4170)) * 0.10f * (0.5f + 0.5f * x) : 0; return (ch + sc) * sinf(PI * t / 1.6f); });
        { float p = 0; make(S_LAUGH, 1.5f, [&](float t) {   // small, wet, and not quite in time
            float k = fmodf(t * 5.2f, 1.0f), f = (430 - 110 * k - 60 * t) * (1 + 0.02f * sinf(t * 60)); p += f / RATE; float s = 0; for (int h = 1; h < 8; h++) { float q = (f * h - 950) / 420; s += sinf(2 * PI * p * h) * (expf(-q * q) + 0.10f); } return (s * 0.5f + n() * 0.35f) * powf(1 - k, 1.6f) * (1 - t / 1.5f); }); }
        make(S_WIN, 4.0f, [&](float t) { float s = 0; float f[4] = { 110, 164.8f, 220, 277.2f }; for (int i = 0; i < 4; i++) s += sinf(2 * PI * f[i] * t + sinf(t * 3 + i)) * tmin(1.0f, t * 2) * expf(-t * 0.6f); return s; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2];
        for (int i = 0; i < N; i++) {   // a low wet drone: the body's insides at work
            float x = n(); d1 += (x - d1) * 0.004f; d2 += (d1 - d2) * 0.01f; dph += 1.0f / RATE;
            float s = (d1 * 0.5f + sinf(2 * PI * 38 * dph) * 0.03f * (0.6f + 0.4f * sinf(dph * 0.7f))) * drone;
            float u = under > 0 ? d2 * 2.0f * under : 0; m[i * 2] = s + u; m[i * 2 + 1] = s * 0.9f + u;
            if (rainV > 0) { float y = n(); r1 += (y - r1) * 0.3f; r2 += (r1 - r2) * 0.03f; float drop = rnd01(r) < 0.002f * rainV ? n() * 0.5f : 0; float sR = ((r1 - r2) * 0.12f + drop * 0.2f) * rainV; m[i * 2] += sR; m[i * 2 + 1] += sR * 0.9f + n() * 0.004f * rainV; }
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i] * 0.8f; x = x / (1 + fabsf(x) * 0.6f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init() {
        InitializeCriticalSection(&cs); synth();
        WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float rate) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1) {
        float d = len(rel), g = gain * 6.0f / (6.0f + d * d * 0.15f); if (g < 0.01f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.7f : 0;
        add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate * (0.94f + rnd() * 0.12f));
    }
};

// audio.h - every sound is synthesized. Effects are made at startup; the talk in the room and the jukebox live in the mixer thread (waveOut).
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>
enum { S_CLICK, S_CLINK, S_CLINK2, S_CLINK3, S_PUT, S_SET, S_BREAK, S_BREAK2, S_GLASS, S_SCRAPE, S_STEP, S_STEP2, S_DOOR, S_BELL, S_CASH, S_GASP, S_GASP2, S_CLAP, S_CLAP2, S_CLAP3, S_BUMP, S_OOF, S_TICK, S_END, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5; struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; Rng r;
    volatile float volSfx = 0.8f, volMus = 0.5f, talk = 1;   // talk: how loud the room is; it goes quiet when the pile leans
    float n() { return r.f() * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { auto& s = snd[id]; s.resize((size_t)(secs * RATE)); for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : s) pk = tmax(pk, fabsf(x)); size_t m = s.size(); for (size_t i = 0; i < m; i++) s[i] *= tmin(1.0f, (m - i) / 600.0f) * tmin(1.0f, i / 12.0f) / pk; }
    void synth() {
        const float T = 2 * PI; float a = 0, b = 0, e = 0; Rng q; q.s = 991;
        // china: a handful of tones that don't fit together, the high ones gone first
        auto china = [&](float t, float f, float d) { if (t < 0) return 0.0f; static const float R[6] = { 1, 1.51f, 2.27f, 2.93f, 3.88f, 5.1f }, A[6] = { 1, .7f, .8f, .5f, .4f, .25f }; float s = 0; for (int i = 0; i < 6; i++) s += A[i] * sinf(T * f * R[i] * t) * expf(-t * d * (1 + i * .55f)); return s * tmin(1.0f, t * 3000); };
        auto thud = [&](float t, float f, float d) { return t < 0 ? 0.0f : sinf(T * (f * t + f * .03f * (1 - expf(-t * 40)))) * expf(-t * d) * tmin(1.0f, t * 700); };
        auto band = [&](float hi, float lo) { a += (n() - a) * hi; b += (a - b) * lo; return a - b; }; auto zero = [&]() { a = b = e = 0; };
        make(S_CLICK, .06f, [&](float t) { return thud(t, 620, 70) + .3f * thud(t, 1700, 120); }); make(S_CLINK, .30f, [&](float t) { return china(t, 1850, 22); }); make(S_CLINK2, .26f, [&](float t) { return china(t, 2350, 27); }); make(S_CLINK3, .34f, [&](float t) { return china(t, 1430, 19) + .4f * china(t - .035f, 1980, 30); });
        zero(); make(S_PUT, .34f, [&](float t) { return china(t, 1120, 17) + .7f * thud(t, 260, 45) + .4f * china(t - .028f, 1310, 26); }); zero(); make(S_SET, .8f, [&](float t) { return thud(t, 120, 16) * 1.3f + china(t, 900, 11) * .7f + china(t - .05f, 1240, 14) * .6f + china(t - .11f, 1620, 18) * .5f + china(t - .17f, 1450, 20) * .3f; });
        auto smash = [&](int id, float len, float f0, int bits, float body) { struct B { float t, f, d, a; }; std::vector<B> v; for (int i = 0; i < bits; i++) { B x = { q.f() * q.f() * len * .72f, f0 * q.f(.8f, 3.2f), q.f(18, 55), q.f(.3f, 1) }; x.a *= 1 - x.t / len; v.push_back(x); } zero(); make(id, len, [&](float t) { float s = band(.85f, .25f) * 2.6f * expf(-t * 24) + body * thud(t, 170, 30); for (B& x : v) if (t >= x.t && t < x.t + .25f) s += china(t - x.t, x.f, x.d) * x.a * .55f; return s; }); };
        smash(S_BREAK, .85f, 1500, 22, 1); smash(S_BREAK2, 1.05f, 1150, 30, 1.3f); smash(S_GLASS, .8f, 2900, 34, .3f);
        zero(); make(S_SCRAPE, .75f, [&](float t) { e += (n() - e) * .02f; float f = 235 + 60 * sinf(t * 11) + e * 90, p = fmodf(t * f, 1.0f); float x = (p < .5f ? 1.f : -1.f) * .5f + (p * 2 - 1); return (x * (.5f + .5f * fabsf(sinf(t * 37))) + band(.6f, .2f)) * sinf(PI * clampf(t / .75f, 0, 1)); });
        zero(); make(S_STEP, .14f, [&](float t) { return thud(t, 95, 42) + band(.4f, .06f) * 1.0f * expf(-t * 45); }); zero(); make(S_STEP2, .14f, [&](float t) { return thud(t, 82, 40) + band(.35f, .06f) * .9f * expf(-t * 40); });
        zero(); make(S_DOOR, .9f, [&](float t) { float s = 0; for (int i = 0; i < 3; i++) s += thud(t - i * .27f, 88 - i * 6.f, 18) * powf(.5f, (float)i); return s + .10f * sinf(T * (420 + 60 * sinf(t * 14)) * t) * expf(-t * 4) + band(.12f, .02f) * expf(-t * 6); });
        make(S_BELL, 1.4f, [&](float t) { return (sinf(T * 2093 * t) + .5f * sinf(T * 4210 * t) * expf(-t * 4) + .3f * sinf(T * 6480 * t) * expf(-t * 9)) * expf(-t * 3.6f) * tmin(1.0f, t * 900); });
        zero(); make(S_CASH, .95f, [&](float t) { float s = thud(t, 180, 40) + band(.7f, .2f) * expf(-t * 30); float u = t - .14f; if (u > 0) s += (sinf(T * 1568 * u) + .6f * sinf(T * 2637 * u) + .3f * sinf(T * 4186 * u)) * expf(-u * 5) * .8f; return s; });
        // a room drawing breath: noise shaped by a mouth
        auto breath = [&](int id, float len, float f1, float f2) { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; make(id, len, [&](float t) { float u = t / len, x = n(), f = lerpf(f1, f2, u), w = T * f / RATE, k = .965f; x1 += w * (x - x1 * (1 - k) * 8 - x2); x2 += w * x1; float g = w * 2.1f; y1 += g * (x - y1 * (1 - k) * 8 - y2); y2 += g * y1; return (x1 + .6f * y1) * sinf(PI * powf(u, .7f)); }); };
        breath(S_GASP, .42f, 620, 1150); breath(S_GASP2, .36f, 820, 1420);
        auto clap = [&](int id, float f) { float x1 = 0, x2 = 0; make(id, .09f, [&](float t) { float w = T * f / RATE; x1 += w * (n() * expf(-t * 70) - x1 * .45f - x2); x2 += w * x1; return x1; }); }; clap(S_CLAP, 1150); clap(S_CLAP2, 1500); clap(S_CLAP3, 900);
        zero(); make(S_BUMP, .22f, [&](float t) { return thud(t, 105, 24) + band(.2f, .04f) * expf(-t * 25); }); make(S_OOF, .28f, [&](float t) { float f = 190 - 260 * t, p = fmodf(t * f, 1.0f); return (sinf(T * p) + .5f * sinf(T * 2 * p) + .35f * sinf(T * 3 * p)) * sinf(PI * powf(t / .28f, .5f)); });
        make(S_TICK, .05f, [&](float t) { return china(t, 2600, 90); }); make(S_END, 2.6f, [&](float t) { static const float f[5] = { 349.2f, 440, 523.3f, 659.3f, 784 }; float s = 0; for (int i = 0; i < 5; i++) { float u = t - i * .09f; if (u > 0) s += (sinf(T * f[i] * u + .8f * expf(-u * 6) * sinf(T * f[i] * u))) * expf(-u * 1.9f) * tmin(1.0f, u * 200); } return s; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    // ---- the jukebox: slow, greasy electric piano funk in D minor, through one small speaker
    struct Note { float t, f, a, d; int k; } nt[24] = {}; int nn = 0, lastSt = -1; double beat = 0; float mv = 0, tk = 0, lpL = 0, hpL = 0; std::vector<float> dl; size_t dp = 0;
    struct Talker { float t = 0, len = 0, gap = 0, f = 140, a = 0, ph = 0, x1 = 0, x2 = 0, F = 500, G = 500, pan = .5f; } tl[7];
    void note(int semi, float a, float d, int k) { Note& q = nt[nn++ % 24]; q.t = 0; q.f = 73.42f * powf(2, semi / 12.0f); q.a = a; q.d = d; q.k = k; }
    void mix(short* o) {
        static float m[N * 2]; const float T = 2 * PI; static const int CH[4][4] = { {24,27,31,34},{22,27,29,33},{20,24,27,31},{19,25,28,31} }, RT[4] = { 0, 5, -4, -5 }; mv += (volMus - mv) * .05f; tk += (talk * volSfx - tk) * .03f;
        for (int i = 0; i < N; i++) {
            beat += 88 / 60.0 / RATE; int st = (int)(beat * 4), q = st & 15, c = (st / 16) & 3; float M = 0;
            if (st != lastSt) { lastSt = st; int rt = RT[c]; if (q == 0) note(rt, .30f, 3.2f, 0); if (q == 3) note(rt + 12, .16f, 9, 0); if (q == 6) note(rt, .22f, 5, 0); if (q == 10) note(rt + 7, .20f, 5, 0); if (q == 13) note(rt + 10, .17f, 6, 0); if (q == 2 || q == 7 || q == 10) for (int k = 0; k < 4; k++) note(CH[c][k], q == 2 ? .055f : .040f, q == 7 ? 9.f : 3.f, 1); if (q % 2 == 0) note(0, q % 4 == 2 ? .035f : .018f, q % 8 == 6 ? 16.f : 55.f, 2); if (q == 4 || q == 12) note(0, .075f, 26, 3); if (q == 0 || q == 9) note(0, .30f, 14, 4);
                if ((st / 64) % 2 == 1 && r.f() < .34f) { static const int SC[6] = { 36, 39, 41, 43, 46, 48 }; note(SC[r.i(6)], .05f, 3.2f, 1); } }
            for (Note& z : nt) if (z.a > .0004f) { z.t += 1.0f / RATE; float t = z.t, ph = fmodf(z.f * t, 1.0f) * T, e = tmin(1.0f, t * 300) * expf(-t * z.d), s = z.k == 0 ? sinf(ph) + .45f * sinf(2 * ph) * expf(-t * 7) : z.k == 1 ? sinf(ph + 1.5f * expf(-t * 6) * sinf(ph)) * (.8f + .2f * sinf(T * 5.1f * t)) : z.k == 2 ? n() : z.k == 3 ? n() * .8f + sinf(T * 185 * t) : sinf(T * (48 * t + 1.6f * (1 - expf(-t * 30)))); M += s * e * z.a; if (t > 4) z.a = 0; }
            lpL += (M - lpL) * .42f; hpL += (lpL - hpL) * .012f; float mu = (lpL - hpL), ec = dl[dp]; dl[dp] = mu + ec * .35f; dp = (dp + 1) % dl.size(); mu += ec * .22f; float L = mu * mv * 1.5f, R = mu * mv * 1.25f;
            // the room talking: seven voices made of a buzz and one resonance that keeps changing its vowel
            for (Talker& v : tl) { v.t += 1.0f / RATE; if (v.t > v.len + v.gap) { v.t = 0; v.len = r.f(.09f, .26f); v.gap = r.f() < .14f ? r.f(.4f, 2.6f) : r.f(.01f, .05f); if (v.gap > .4f) { v.f = r.f() < .5f ? r.f(95, 135) : r.f(170, 235); v.pan = r.f(); } v.G = r.f(330, 1150); v.a = r.f(.4f, 1); } if (v.t < v.len) { v.F += (v.G - v.F) * .0012f; float u = v.t / v.len; v.ph += v.f * (1.1f - .15f * u) / RATE; v.ph -= floorf(v.ph); float x = ((v.ph * 2 - 1) + n() * .25f) * sinf(PI * u) * v.a, w = T * v.F / RATE; v.x1 += w * (x - v.x1 * .28f - v.x2); v.x2 += w * v.x1; float s = v.x1 * .022f * tk; L += s * (1.2f - v.pan); R += s * (.2f + v.pan); } }
            m[i * 2] = L; m[i * 2 + 1] = R;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = (s[p] + (s[p + 1] - s[p]) * fr) * volSfx; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N * 2; i++) { float x = m[i]; x = x / (1 + fabsf(x) * .4f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 31000); }
    }
    void init() {
        InitializeCriticalSection(&cs); dl.assign((size_t)(RATE * .19f), 0); r.s = 4242; for (Talker& v : tl) { v.len = .1f; v.gap = r.f(0, 2); } synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float gain = .5f, float rate = 1, float pan = 0) { if (!ok || id < 0 || gain < .004f) return; Voice v = { &snd[id], 0, rate, gain * (1 - tmax(0.0f, pan)), gain * (1 + tmin(0.0f, pan)) }; EnterCriticalSection(&cs); if (voices.size() < 48) voices.push_back(v); LeaveCriticalSection(&cs); }
};

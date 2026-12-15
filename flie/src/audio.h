// audio.h - everything is synthesised. The engine is generated live in the mixer from the flight model: a piston
// engine is a train of exhaust pulses at the firing rate (rpm / 60 * cylinders / 2) through a filter that opens with
// the throttle, plus the beat of the propeller blades; a turbojet is filtered roar plus a compressor whine that rises
// with the spool; a rocket is a crackling wall of noise. Wind rises with airspeed, tyres rumble, a stall horn bleats.
// In the hangar a little swing tune plays on the radio.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_CLICK, S_CLICK2, S_CRASH, S_CHIRP, S_GEAR, S_FLAP, S_SUCCESS, S_FAIL, S_CASH, S_THUD, S_CLANK, S_RESEARCH, S_RING,
           I_PLUCK, I_BASS, I_BELL, I_KICK, I_SNARE, I_HAT, I_BRUSH, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, musicVol; u32 r;
    // live parameters from the game
    volatile int engType, engCyl, engCount, engBlades; volatile float engRpm, engThr, jetSpool, rocketK, wind, rumble, scrape, horn, music, flight, inside;
    // synth state
    float sRpm, sThr, sSpool, sRock, sWind, sRum, sScr, fPh[2], bPh[2], pulseAmp[2], lp1, lp2, lp3, jb1, jb2, jl, whPh, wl1, wl2, rl1, rl2, rk1, rk2, hornPh, hornT, sMus, crack; int curSong; double musT, nextT; int stepN;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    void synth() {
        r = 12345; float a = 0, b = 0, c = 0;
        make(S_CLICK, 0.05f, [&](float t) { return sinf(2 * PI * 1400 * t) * expf(-t * 90) + n() * expf(-t * 400) * 0.3f; });
        make(S_CLICK2, 0.12f, [&](float t) { float f = t < 0.05f ? 700.0f : 1050.0f; return sinf(2 * PI * f * t) * expf(-fmodf(t, 0.05f) * 30); });
        a = b = 0; make(S_CRASH, 2.5f, [&](float t) { float x = n(); a += (x - a) * (0.08f + 0.3f * expf(-t * 3)); b += (a - b) * 0.05f; float boom = sinf(2 * PI * (40 + 30 * expf(-t * 6)) * t) * expf(-t * 2.5f); float metal = (sinf(2 * PI * 310 * t) + sinf(2 * PI * 733 * t) * 0.6f + sinf(2 * PI * 1187 * t) * 0.4f) * expf(-t * 4) * 0.3f; return (a * 1.5f + b * 2.0f) * expf(-t * 1.3f) + boom * 1.2f + metal * (n() > 0.5f ? 1.0f : 0.6f); });
        a = 0; make(S_CHIRP, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.25f; return (a * 0.8f + sinf(2 * PI * (900 - 600 * t) * t) * 0.4f) * expf(-t * 14) * tmin(1.0f, t * 300); });
        a = 0; make(S_GEAR, 1.6f, [&](float t) { a += (130 + 30 * sinf(t * 3)) / RATE; float saw = (a - floorf(a)) * 2 - 1; float env = tmin(1.0f, t * 8) * (1 - smooth(1.2f, 1.6f, t)); float clunk = t > 1.35f ? sinf(2 * PI * 90 * (t - 1.35f)) * expf(-(t - 1.35f) * 30) * 3 : 0; return saw * env * 0.4f + n() * env * 0.1f + clunk; });
        a = 0; make(S_FLAP, 0.7f, [&](float t) { a += 220.0f / RATE; float saw = (a - floorf(a)) * 2 - 1; return saw * sinf(PI * t / 0.7f) * 0.5f + n() * 0.05f; });
        make(S_SUCCESS, 1.8f, [&](float t) { static const float NT[5] = { 67, 72, 76, 79, 84 }; float s = 0; for (int k = 0; k < 5; k++) { float u = t - k * 0.09f; if (u < 0) continue; float f = mtof(NT[k]); s += (sinf(2 * PI * f * u) + 0.3f * sinf(4 * PI * f * u) * expf(-u * 6)) * expf(-u * (k == 4 ? 1.8f : 7)); } return s; });
        a = 0; make(S_FAIL, 1.3f, [&](float t) { float f = t < 0.4f ? 220.0f : t < 0.8f ? 207.7f : 196.0f; a += f / RATE; float sq = (a - floorf(a)) < 0.5f ? 1.0f : -1.0f; return sq * 0.4f * expf(-fmodf(t, 0.4f) * 3) * (1 - smooth(1.0f, 1.3f, t)); });
        make(S_CASH, 0.7f, [&](float t) { float s = 0; for (int k = 0; k < 3; k++) { float u = t - k * 0.07f; if (u < 0) continue; float f = 1800 + k * 400; s += (sinf(2 * PI * f * u) + 0.5f * sinf(2 * PI * f * 2.7f * u)) * expf(-u * 12); } return s + n() * expf(-t * 60) * 0.3f; });
        a = 0; make(S_THUD, 0.4f, [&](float t) { float x = n(); a += (x - a) * 0.06f; return sinf(2 * PI * 70 * t) * expf(-t * 12) + a * 3 * expf(-t * 18); });
        make(S_CLANK, 0.5f, [&](float t) { return (sinf(2 * PI * 523 * t) + 0.7f * sinf(2 * PI * 1347 * t) + 0.5f * sinf(2 * PI * 2211 * t)) * expf(-t * 10) + n() * expf(-t * 80) * 0.5f; });
        make(S_RESEARCH, 1.4f, [&](float t) { float s = 0; for (int k = 0; k < 4; k++) { float u = t - k * 0.12f; if (u < 0) continue; float f = mtof(60 + k * 4 + (k == 3 ? 3 : 0)); s += sinf(2 * PI * f * u + 1.5f * sinf(2 * PI * f * 2 * u) * expf(-u * 5)) * expf(-u * 3); } return s; });
        make(S_RING, 0.5f, [&](float t) { return (sinf(2 * PI * 1320 * t) + 0.6f * sinf(2 * PI * 1980 * t)) * expf(-t * 7); });
        // the radio band
        { int L = 200; std::vector<float> dl(L); float p = 0; for (int i = 0; i < L; i++) { p += (n() - p) * 0.7f; dl[i] = p; } int idx = 0;
          make(I_PLUCK, 1.6f, [&](float t) { int j = (idx + 1) % L; float y = dl[idx]; dl[idx] = (dl[idx] + dl[j]) * 0.4985f; idx = j; return y * (1 + 0.3f * expf(-t * 30)); }); }
        make(I_BASS, 1.0f, [&](float t) { float f = 55; return (sinf(2 * PI * f * t) + 0.4f * sinf(4 * PI * f * t) * expf(-t * 4)) * tmin(1.0f, t * 200) * expf(-t * 3.5f); });
        make(I_BELL, 1.3f, [&](float t) { float f = 440; return (sinf(2 * PI * f * t + 0.6f * sinf(2 * PI * f * t) * expf(-t * 5)) + 0.3f * sinf(2 * PI * f * 2.0f * t) * expf(-t * 4)) * tmin(1.0f, t * 300) * expf(-t * 3.0f); });
        a = 0; make(I_KICK, 0.3f, [&](float t) { a += (50 + 90 * expf(-t * 30)) / RATE; return sinf(2 * PI * a) * expf(-t * 12); });
        a = b = 0; make(I_SNARE, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.5f; b += (a - b) * 0.12f; return (a - b) * expf(-t * 16) + sinf(2 * PI * 190 * t) * expf(-t * 30) * 0.4f; });
        a = 0; make(I_HAT, 0.07f, [&](float t) { float x = n(); a += (x - a) * 0.6f; return (x - a) * expf(-t * 55); });
        a = c = 0; make(I_BRUSH, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.3f; return (x - a) * tmin(1.0f, t * 40) * expf(-t * 12); });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }

    // ------------------------------------------------------------------ hangar radio: a brushed swing tune in B flat
    void note(int id, float midi, float base, float g, float delay, float pan = 0) { float k = g * musicVol * sMus; if (k < 0.002f) return; addLocked(id, k * sqrtf(0.5f * (1 - pan)) * 1.4f, k * sqrtf(0.5f * (1 + pan)) * 1.4f, mtof(midi) / base, delay); }
    float stepLen() const { return 60.0f / 132.0f / 2.0f; }
    void playStep(int st, float dly) {
        int bar = st / 8, s = st % 8, pbar = bar % 8; u32 seed = (u32)((bar / 8) % 2 * 100 + pbar * 10 + s); int key = 58;
        static const int ROOT[8] = { 0, 0, 5, 5, 7, 5, 0, 7 }; int rt = ROOT[pbar];
        static const int WALK[4] = { 0, 4, 7, 9 }; if (s % 2 == 0) note(I_BASS, (float)(key - 24 + rt + WALK[s / 2]), 55, 0.5f, dly);
        if (s == 2 || s == 6) { int ch[4] = { rt + 4, rt + 7, rt + 10, rt + 14 }; for (int k = 0; k < 4; k++) note(I_PLUCK, (float)(key - 12 + ch[k]), 220.5f, 0.1f, dly + k * 0.008f, -0.3f); }
        note(I_BRUSH, 69, 440, s % 2 ? 0.05f : 0.09f, dly, 0.3f); if (s == 2 || s == 6) note(I_HAT, 69, 440, 0.07f, dly, 0.3f); if (s == 0) note(I_KICK, 69, 440, 0.22f, dly);
        static const int SC[6] = { 0, 2, 4, 7, 9, 10 }; float h = hashf((int)seed, 3, 77); if ((s % 2 == 0 && h < 0.55f) || h < 0.15f) { int deg = (int)(hashf((int)seed, 9, 78) * 6); note(I_BELL, (float)(key + 12 + rt + SC[deg] - (rt > 4 ? 12 : 0)), 440, 0.13f, dly, 0.25f); }
    }
    void sequence() {
        double end = musT + (double)N / RATE; float sl = stepLen(); float swing = 0.33f;
        if (sMus < 0.01f && music < 0.01f) { musT = end; nextT = end; return; }
        while (nextT < end) { float dly = (float)(nextT - musT); if (dly < 0) dly = 0; playStep(stepN, dly); stepN++; nextT = musT + dly + sl * ((stepN % 2) ? (1 + swing) : (1 - swing)); }
        musT = end;
    }
    // ------------------------------------------------------------------ the mixer
    void mixInto(short* o) {
        static float m[N * 2];
        EnterCriticalSection(&cs); sequence(); LeaveCriticalSection(&cs);
        int et = engType, cyl = tmax(1, (int)engCyl), cnt = tmax(1, (int)engCount), nb = tmax(2, (int)engBlades); float fl = flight, ins = inside;
        for (int i = 0; i < N; i++) {
            sRpm += (engRpm - sRpm) * 0.0006f; sThr += (engThr - sThr) * 0.0008f; sSpool += (jetSpool - sSpool) * 0.0006f; sRock += (rocketK - sRock) * 0.002f; sWind += (wind - sWind) * 0.0005f; sRum += (rumble - sRum) * 0.002f; sScr += (scrape - sScr) * 0.003f; sMus += (music - sMus) * 0.00005f;
            float L = 0, R = 0;
            if (fl > 0.5f) {
                if (et == 1 && sRpm > 30) {   // piston + propeller
                    for (int e = 0; e < tmin(cnt, 2); e++) { float det = e ? 1.013f : 1.0f; float ff = sRpm / 60 * cyl * 0.5f * det; float prev = fPh[e]; fPh[e] += ff / RATE; if (fPh[e] >= 1) { fPh[e] -= 1; pulseAmp[e] = 0.7f + 0.6f * rnd01(r); } (void)prev;
                        float pulse = expf(-fPh[e] * (5 + 9 * (1 - sThr))) * pulseAmp[e] - 0.15f; bPh[e] += sRpm / 60 * nb * det / RATE; if (bPh[e] > 1) bPh[e] -= 1;
                        float beat = sinf(2 * PI * bPh[e]) * 0.5f + sinf(4 * PI * bPh[e]) * 0.2f; float x = pulse * (0.5f + 0.7f * sThr) + beat * (0.15f + 0.3f * sThr) + n() * 0.05f * sThr;
                        if (e == 0) L += x; else R += x; }
                    if (cnt == 1) R = L; else { float mm = (L + R) * 0.5f; L = L * 0.8f + mm * 0.2f; R = R * 0.8f + mm * 0.2f; }
                    float cut = 0.05f + 0.25f * sThr * (1 - ins * 0.4f); lp1 += (L - lp1) * cut; lp2 += (R - lp2) * cut; lp3 += (lp1 - lp3) * 0.6f; L = lp3 * (0.35f + 0.45f * sThr); R = (lp2 * 0.5f + lp3 * 0.5f) * (0.35f + 0.45f * sThr);
                } else if (et == 2) {   // turbojet
                    float x = n(); float c1 = 0.02f + 0.1f * sSpool; jb1 += (x - jb1) * c1; jb2 += (jb1 - jb2) * c1; float roar = (jb1 - jb2 * 0.6f) * (0.3f + 1.4f * sSpool * sSpool);
                    jl += (x - jl) * 0.4f; float hiss = (x - jl) * 0.08f * sSpool; whPh += (900 + 4200 * sSpool) / RATE; if (whPh > 1) whPh -= 1; float whine = (sinf(2 * PI * whPh) + 0.3f * sinf(6 * PI * whPh)) * 0.07f * smooth(0.1f, 0.4f, sSpool);
                    L = R = (roar * 1.4f + hiss + whine) * (ins > 0.5f ? 0.7f : 1.0f);
                }
                if (sRock > 0.01f) {   // rocket
                    float x = n(); rk1 += (x - rk1) * 0.15f; rk2 += (rk1 - rk2) * 0.08f; if (rnd01(r) < 0.002f) crack = 1; crack *= 0.995f; float rr = (rk1 * 0.7f + rk2 * 1.4f + x * crack * 0.6f) * sRock * 1.3f; L += rr; R += rr;
                }
                // wind over the airframe
                float y = n(); float wc = clampf(0.01f + sWind / 900, 0.01f, 0.35f); wl1 += (y - wl1) * wc; wl2 += (wl1 - wl2) * wc; float wg = clampf(sWind * sWind / 9000, 0, 1.2f) * (ins > 0.5f ? 0.55f : 1.0f); float wind_ = (wl1 - wl2 * 0.5f) * wg; L += wind_; R += wind_ * 0.95f;
                // tyres and scraping
                float z = n(); rl1 += (z - rl1) * 0.05f; rl2 += (rl1 - rl2) * 0.3f; float rum = rl2 * clampf(sRum / 60, 0, 1) * 1.6f; L += rum; R += rum;
                if (sScr > 0.05f) { float sc = (z - rl1) * clampf(sScr / 20, 0, 1) * 0.6f; L += sc; R += sc; }
                // stall horn
                if (horn > 0.5f) { hornT += 1.0f / RATE; hornPh += 440.0f / RATE; if (hornPh > 1) hornPh -= 1; float g = fmodf(hornT, 0.5f) < 0.3f ? 1.0f : 0.0f; float hs = (hornPh < 0.5f ? 0.14f : -0.14f) * g; L += hs; R += hs; }
            }
            m[i * 2] = L * 0.55f; m[i * 2 + 1] = R * 0.55f;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), x = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += x * v.l; m[i * 2 + 1] += x * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float x = m[i] * vol; x = x / (1 + fabsf(x) * 0.5f) * 1.2f; o[i] = (short)(clampf(x, -1, 1) * 32000); }
    }
    void init(float vol, float mus) {
        ok = false; volume = vol; musicVol = mus; quit = false; engType = 0; engCyl = 4; engCount = 1; engBlades = 2; engRpm = engThr = jetSpool = rocketK = wind = rumble = scrape = horn = music = flight = inside = 0;
        sRpm = sThr = sSpool = sRock = sWind = sRum = sScr = 0; fPh[0] = fPh[1] = bPh[0] = bPh[1] = 0; pulseAmp[0] = pulseAmp[1] = 1; lp1 = lp2 = lp3 = jb1 = jb2 = jl = whPh = wl1 = wl2 = rl1 = rl2 = rk1 = rk2 = hornPh = hornT = sMus = crack = 0; musT = nextT = 0; stepN = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void addLocked(int id, float l, float rr, float rate, float delay) { if (!ok) return; Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 64) voices.push_back(v); }
    void add(int id, float l, float rr, float rate, float delay) { if (!ok) return; EnterCriticalSection(&cs); addLocked(id, l, rr, rate, delay); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate, 0); }
};

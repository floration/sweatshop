// audio.h - every sound is synthesised at startup (no samples): nail gun, drill, block and slab placement, wood
// cracking and groaning, nails tearing out, masonry crumbling, glass, steel, explosions. Continuous beds are made
// live in the mixer: wind, fire crackle, the dozer's diesel, the saw, the torch and the extinguisher.
#pragma once
#include "base.h"
#include <windows.h>
#include <mmsystem.h>

enum Snd { S_NAIL, S_SCREW, S_PLACE_WOOD, S_PLACE_SHEET, S_PLACE_BLOCK, S_POUR, S_PLACE_STEEL, S_HIT_WOOD, S_HIT_BIG, S_HIT_MASON, S_HIT_METAL, S_HIT_DRYWALL,
           S_GLASS, S_CRACK, S_POP, S_CRUMBLE, S_CCRACK, S_CREAK, S_BOOM, S_SWING, S_IGNITE, S_UI, S_UI2, S_ERR, S_CLICK, S_ARM, S_STEP, S_THUD, S_RATTLE, S_SAWCUT,
           S_SHOT, S_RICO, S_SLING, S_LAUNCH, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 4;
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; int delay; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume; u32 r;
    volatile float fireK, engineK, engineRpm, sawK, torchK, sprayK, windK;
    float w1, w2, f1, f2, fcr, enPh, enPh2, sw1, sawPh, t1_, t2_, sp1, sp2, lfoT;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    void synth() {
        r = 4242; float a = 0, b = 0, c = 0, d = 0;
        // pneumatic nailer: a hard knock, the driver ringing, and a puff of air
        a = b = 0; make(S_NAIL, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.5f; b += (a - b) * 0.05f; float knock = sinf(2 * PI * 170 * t) * expf(-t * 60) * 1.2f + (a - b) * expf(-t * 90) * 1.5f; float ring = sinf(2 * PI * 2350 * t) * expf(-t * 40) * 0.25f; float air = x * expf(-(t - 0.03f) * (t - 0.03f) * 2000) * 0.25f; return knock + ring + air; });
        // cordless drill: a motor whine that bites in
        a = 0; make(S_SCREW, 0.5f, [&](float t) { float f = 380 + 260 * smooth(0, 0.08f, t) - 120 * smooth(0.3f, 0.45f, t); a += f / RATE; float saw = (a - floorf(a)) * 2 - 1; float sq = fmodf(a * 6, 1.0f) < 0.5f ? 1.f : -1.f; return (saw * 0.5f + sq * 0.15f + n() * 0.15f) * tmin(1.0f, t * 30) * (1 - smooth(0.4f, 0.5f, t)); });
        a = b = 0; make(S_PLACE_WOOD, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.2f; return sinf(2 * PI * 210 * t) * expf(-t * 35) + sinf(2 * PI * 470 * t) * expf(-t * 50) * 0.5f + a * expf(-t * 60) * 1.5f; });
        a = 0; make(S_PLACE_SHEET, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.35f; return a * expf(-t * 30) * 1.6f + sinf(2 * PI * 120 * t) * expf(-t * 25) * 0.7f; });
        a = b = 0; make(S_PLACE_BLOCK, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.4f; b += (x - b) * 0.08f; float clack = (sinf(2 * PI * 900 * t) + 0.6f * sinf(2 * PI * 1530 * t)) * expf(-t * 70) + a * expf(-t * 80); float scrape = (x - b) * 0.3f * smooth(0.06f, 0.1f, t) * (1 - smooth(0.25f, 0.45f, t)) * (0.6f + 0.4f * sinf(t * 90)); return clack + scrape; });
        a = b = c = 0; make(S_POUR, 1.2f, [&](float t) { float x = n(); a += (x - a) * 0.03f; b += (a - b) * 0.2f; float glop = 0; for (int k = 0; k < 6; k++) { float u = t - 0.05f - k * 0.16f; if (u > 0) glop += sinf(2 * PI * (90 + 30 * k - 60 * u) * u) * expf(-u * 14) * 0.5f; } return (a * 4 + glop) * tmin(1.0f, t * 10) * (1 - smooth(0.9f, 1.2f, t)); });
        make(S_PLACE_STEEL, 1.0f, [&](float t) { return (sinf(2 * PI * 310 * t) + 0.7f * sinf(2 * PI * 811 * t) * expf(-t * 3) + 0.5f * sinf(2 * PI * 1597 * t) * expf(-t * 5) + 0.3f * sinf(2 * PI * 2390 * t) * expf(-t * 7)) * expf(-t * 3.5f) + n() * expf(-t * 200) * 0.5f; });
        a = b = 0; make(S_HIT_WOOD, 0.3f, [&](float t) { float x = n(); a += (x - a) * 0.25f; return sinf(2 * PI * 260 * t) * expf(-t * 40) + sinf(2 * PI * 620 * t) * expf(-t * 60) * 0.4f + a * expf(-t * 50) * 1.2f; });
        a = b = 0; make(S_HIT_BIG, 0.7f, [&](float t) { float x = n(); a += (x - a) * 0.06f; b += (x - b) * 0.3f; return sinf(2 * PI * (70 + 40 * expf(-t * 20)) * t) * expf(-t * 9) * 1.3f + a * expf(-t * 12) * 3 + b * expf(-t * 40) * 0.5f; });
        a = b = 0; make(S_HIT_MASON, 0.4f, [&](float t) { float x = n(); a += (x - a) * 0.5f; b += (x - b) * 0.1f; return (sinf(2 * PI * 700 * t) + 0.5f * sinf(2 * PI * 1180 * t)) * expf(-t * 60) * 0.6f + (a - b) * expf(-t * 25) * 1.2f; });
        make(S_HIT_METAL, 0.9f, [&](float t) { return (sinf(2 * PI * 520 * t) + 0.8f * sinf(2 * PI * 1373 * t) + 0.5f * sinf(2 * PI * 2471 * t) + 0.3f * sinf(2 * PI * 3301 * t) * expf(-t * 6)) * expf(-t * 6) + n() * expf(-t * 250) * 0.6f; });
        a = b = 0; make(S_HIT_DRYWALL, 0.35f, [&](float t) { float x = n(); a += (x - a) * 0.15f; b += (a - b) * 0.3f; float crun = 0; float g = hashf((int)(t * 900), 1, 9) > 0.7f ? 1.f : 0.f; crun = x * g * expf(-t * 12) * 0.4f; return b * expf(-t * 25) * 3 + crun + sinf(2 * PI * 140 * t) * expf(-t * 40) * 0.4f; });
        {   // glass: a cloud of tiny bright pings and a crash
            float fr[40], tt[40], am[40]; for (int k = 0; k < 40; k++) { fr[k] = 2500 + 5000 * rnd01(r); tt[k] = 0.25f * powf(rnd01(r), 1.6f); am[k] = 0.3f + 0.7f * rnd01(r); } a = 0;
            make(S_GLASS, 1.1f, [&](float t) { float s = 0; for (int k = 0; k < 40; k++) { float u = t - tt[k]; if (u > 0) s += sinf(2 * PI * fr[k] * u) * expf(-u * 25) * am[k] * 0.3f; } float x = n(); a += (x - a) * 0.8f; return s + (x - a) * expf(-t * 18) * 0.9f; }); }
        {   // wood cracking: a burst of sharp crackles and a fibrous tearing snap
            float cr[24], ct[24]; for (int k = 0; k < 24; k++) { ct[k] = 0.18f * powf(rnd01(r), 1.4f); cr[k] = 0.4f + 0.6f * rnd01(r); } a = b = 0;
            make(S_CRACK, 0.7f, [&](float t) { float x = n(); float s = 0; for (int k = 0; k < 24; k++) { float u = t - ct[k]; if (u > 0 && u < 0.01f) s += x * cr[k] * expf(-u * 600); } a += (x - a) * 0.2f; b += (a - b) * 0.04f; float snap = (a - b) * expf(-t * 9) * 2.0f; float body = sinf(2 * PI * 95 * t) * expf(-t * 12) * 0.8f; return s * 1.5f + snap + body; }); }
        a = b = 0; make(S_POP, 0.45f, [&](float t) { float f = 1800 - 1400 * t; a += f / RATE; float sq = sinf(2 * PI * a) * (0.7f + 0.3f * sinf(t * 400)); float env = smooth(0, 0.02f, t) * (1 - smooth(0.12f, 0.2f, t)); float pop = n() * expf(-(t - 0.2f) * (t - 0.2f) * 8000) * 1.5f + sinf(2 * PI * 160 * (t - 0.2f)) * (t > 0.2f ? expf(-(t - 0.2f) * 30) : 0); return sq * env * 0.4f + pop; });
        {   // masonry giving way: chunks knocking and a gravelly slide
            float kt[30], kf[30]; for (int k = 0; k < 30; k++) { kt[k] = 1.1f * powf(rnd01(r), 1.5f); kf[k] = 250 + 900 * rnd01(r); } a = b = 0;
            make(S_CRUMBLE, 1.4f, [&](float t) { float s = 0; for (int k = 0; k < 30; k++) { float u = t - kt[k]; if (u > 0) s += sinf(2 * PI * kf[k] * u) * expf(-u * 50) * 0.5f; } float x = n(); a += (x - a) * 0.25f; b += (a - b) * 0.05f; return s + (a - b) * 2.0f * expf(-t * 2.5f) * (0.5f + 0.5f * vn(t * 30)); }); }
        a = b = 0; make(S_CCRACK, 0.9f, [&](float t) { float x = n(); a += (x - a) * 0.7f; b += (a - b) * 0.08f; float sh = x * expf(-t * 70) * 1.2f; float boom = sinf(2 * PI * (55 + 30 * expf(-t * 15)) * t) * expf(-t * 6) * 1.4f; return sh + (a - b) * expf(-t * 7) + boom; });
        {   // timber groaning under load: a slow, rough, wandering tone
            float ph = 0, q = 0; make(S_CREAK, 1.3f, [&](float t) { float f = 95 + 40 * sinf(t * 2.3f) + 25 * sinf(t * 7.1f); ph += f / RATE; float st = fmodf(ph, 1.0f) < 0.08f ? 1.f : 0.f; q += (st - q) * 0.2f; float rough = 0.6f + 0.4f * vn(t * 60); return (q * 2 - 0.2f) * rough * smooth(0, 0.15f, t) * (1 - smooth(0.9f, 1.3f, t)); }); }
        a = b = c = d = 0; make(S_BOOM, 3.5f, [&](float t) { float x = n(); a += (x - a) * (0.02f + 0.5f * expf(-t * 30)); b += (a - b) * 0.02f; c += (x - c) * 0.004f; float crack = x * expf(-t * 40) * 1.5f; float body = (a - b) * expf(-t * 1.8f) * 5; float rumble = c * 20 * expf(-t * 0.9f); float thump = sinf(2 * PI * (38 + 30 * expf(-t * 8)) * t) * expf(-t * 3) * 1.4f; return crack + body + rumble + thump; });
        a = 0; make(S_SWING, 0.3f, [&](float t) { float x = n(); float f = 0.02f + 0.2f * sinf(PI * t / 0.3f); a += (x - a) * f; return a * sinf(PI * t / 0.3f) * 3; });
        a = b = 0; make(S_IGNITE, 1.0f, [&](float t) { float x = n(); a += (x - a) * (0.05f + 0.2f * expf(-t * 8)); b += (a - b) * 0.02f; return (a - b) * 3 * smooth(0, 0.08f, t) * expf(-t * 3) + sinf(2 * PI * 60 * t) * expf(-t * 6) * 0.5f; });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 1250 * t) * expf(-t * 60); });
        make(S_UI2, 0.12f, [&](float t) { float f = t < 0.05f ? 880.0f : 1320.0f; return sinf(2 * PI * f * t) * expf(-fmodf(t, 0.05f) * 30); });
        make(S_ERR, 0.2f, [&](float t) { return (fmodf(t * 180, 1.0f) < 0.5f ? 1.f : -1.f) * 0.5f * (1 - smooth(0.15f, 0.2f, t)); });
        make(S_CLICK, 0.04f, [&](float t) { return n() * expf(-t * 300) + sinf(2 * PI * 3000 * t) * expf(-t * 200); });
        make(S_ARM, 0.25f, [&](float t) { return sinf(2 * PI * 2200 * t) * (fmodf(t, 0.12f) < 0.06f ? 1.f : 0.f) * 0.6f; });
        a = 0; make(S_STEP, 0.12f, [&](float t) { float x = n(); a += (x - a) * 0.2f; return a * expf(-t * 40) * 2 + sinf(2 * PI * 90 * t) * expf(-t * 50) * 0.4f; });
        a = 0; make(S_THUD, 0.8f, [&](float t) { float x = n(); a += (x - a) * 0.04f; return sinf(2 * PI * (48 + 30 * expf(-t * 25)) * t) * expf(-t * 7) * 1.5f + a * expf(-t * 8) * 4; });
        {   float kt[14], kf[14]; for (int k = 0; k < 14; k++) { kt[k] = 0.45f * rnd01(r); kf[k] = 400 + 1500 * rnd01(r); }
            make(S_RATTLE, 0.6f, [&](float t) { float s = 0; for (int k = 0; k < 14; k++) { float u = t - kt[k]; if (u > 0) s += sinf(2 * PI * kf[k] * u) * expf(-u * 70); } return s; }); }
        // a rifle report: a supersonic crack, the muzzle blast and a short slap back off the ground
        a = b = c = 0; make(S_SHOT, 0.9f, [&](float t) { float x = n(); a += (x - a) * (0.15f + 0.6f * expf(-t * 60)); b += (a - b) * 0.05f; c += (x - c) * 0.01f;
            float crack = x * expf(-t * 400) * 2.0f; float blast = (a - b) * expf(-t * 14) * 3.5f; float thump = sinf(2 * PI * (90 + 60 * expf(-t * 30)) * t) * expf(-t * 18) * 1.0f;
            float u = t - 0.11f; float echo = u > 0 ? (a - b) * expf(-u * 10) * 0.8f : 0; return crack + blast + thump + echo + c * 6 * expf(-t * 4); });
        // a ricochet: a bright whine that falls away
        a = 0; make(S_RICO, 0.45f, [&](float t) { float f = 3200 - 2400 * t; a += f / RATE; return sinf(2 * PI * a) * expf(-t * 7) * 0.6f + n() * expf(-t * 150) * 0.8f; });
        // a slingshot: the bands slapping forward
        a = b = 0; make(S_SLING, 0.25f, [&](float t) { float x = n(); a += (x - a) * 0.3f; b += (a - b) * 0.1f; return (a - b) * expf(-t * 35) * 3 + sinf(2 * PI * (180 - 200 * t) * t) * expf(-t * 25) * 0.8f; });
        // a rocket leaving the tube: a hard pop then the motor roaring off
        a = b = c = 0; make(S_LAUNCH, 1.8f, [&](float t) { float x = n(); a += (x - a) * 0.35f; b += (a - b) * 0.03f; c += (x - c) * 0.08f;
            float pop = (a - b) * expf(-t * 25) * 3 + sinf(2 * PI * (70 + 50 * expf(-t * 20)) * t) * expf(-t * 15); float roar = c * 3.5f * smooth(0.02f, 0.08f, t) * expf(-t * 1.6f) * (0.8f + 0.2f * vn(t * 70)); return pop + roar; });
        a = b = 0; make(S_SAWCUT, 0.5f, [&](float t) { float x = n(); a += (x - a) * 0.6f; b += (x - b) * 0.15f; float crack = (a - b) * expf(-t * 25) * 2; return crack + sinf(2 * PI * 140 * t) * expf(-t * 18) * 0.6f; });
    }
    float vn(float x) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return lerpf(hashf(i, 3, 77), hashf(i + 1, 3, 77), f) * 2 - 1; }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void mixInto(short* o) {
        static float m[N * 2];
        float fk = fireK, ek = engineK, rpm = engineRpm, sk = sawK, tk = torchK, pk = sprayK, wk = windK;
        for (int i = 0; i < N; i++) {
            lfoT += 1.0f / RATE;
            float x = n();
            // wind: slow gusts of filtered noise
            float gust = 0.5f + 0.5f * sinf(lfoT * 0.31f) * sinf(lfoT * 0.13f + 1.3f); w1 += (x - w1) * (0.004f + 0.01f * gust); w2 += (w1 - w2) * 0.05f; float wind = (w1 - w2) * 6 * gust * wk;
            // fire: a roar plus random crackles
            f1 += (x - f1) * 0.03f; f2 += (f1 - f2) * 0.1f; float roar = (f1 - f2) * 3; if (rnd01(r) < 0.0009f * (0.3f + fk)) fcr = 1; fcr *= 0.993f; float crk = x * fcr * fcr; float fire = (roar * 0.6f + crk * 0.8f) * fk;
            // diesel: firing pulses at the crank rate
            enPh += (18 + 32 * rpm) / RATE; if (enPh > 1) enPh -= 1; float pulse = expf(-enPh * 9) - 0.12f; enPh2 += (55 + 90 * rpm) / RATE; float growl = sinf(2 * PI * enPh2) * 0.3f; float engine = (pulse * 0.9f + growl + x * 0.05f) * ek;
            // saw: a buzzing motor and teeth
            sawPh += 115.0f / RATE; float sb = (sawPh - floorf(sawPh)) * 2 - 1; sw1 += (x - sw1) * 0.5f; float saw = (sb * 0.4f + (x - sw1) * 0.5f * (0.6f + 0.4f * sinf(lfoT * 2 * PI * 23))) * sk;
            // torch: a hiss with a low flutter
            t1_ += (x - t1_) * 0.5f; t2_ += (x - t2_) * 0.08f; float torch = ((x - t1_) * 0.5f + (t2_) * 1.2f * (0.8f + 0.2f * sinf(lfoT * 70))) * tk;
            sp1 += (x - sp1) * 0.7f; sp2 += (sp1 - sp2) * 0.3f; float spray = (sp1 - sp2) * 1.4f * pk;
            float L = wind * 0.5f + fire * 0.7f + engine * 0.5f + saw * 0.35f + torch * 0.4f + spray * 0.5f, R = wind * 0.45f + fire * 0.75f + engine * 0.5f + saw * 0.35f + torch * 0.4f + spray * 0.5f;
            m[i * 2] = L; m[i * 2 + 1] = R;
        }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; int i = 0; if (v.delay > 0) { int d = tmin(v.delay, N); v.delay -= d; i = d; } bool done = false;
            for (; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float xx = m[i] * vol; xx = xx / (1 + fabsf(xx) * 0.6f) * 1.25f; o[i] = (short)(clampf(xx, -1, 1) * 32000); }
    }
    void init(float vol) {
        ok = false; volume = vol; quit = false; fireK = engineK = engineRpm = sawK = torchK = sprayK = 0; windK = 0.5f; w1 = w2 = f1 = f2 = fcr = enPh = enPh2 = sw1 = sawPh = t1_ = t2_ = sp1 = sp2 = lfoT = 0;
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void add(int id, float l, float rr, float rate, float delay) { if (!ok) return; EnterCriticalSection(&cs); Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = l; v.r = rr; v.delay = (int)(delay * RATE); if (voices.size() < 64) voices.push_back(v); LeaveCriticalSection(&cs); }
    void ui(int id, float g, float rate = 1) { add(id, g, g, rate, 0); }
    void at(int id, vec3 rel, vec3 right, float gain, float rate = 1, float delay = 0) {
        float d = len(rel), g = gain * 8.0f / (8.0f + d); if (g < 0.004f) return; float pan = d > 0.3f ? clampf(dot(rel, right) / d, -1, 1) * 0.6f : 0; add(id, g * sqrtf(0.5f * (1 - pan)) * 1.4f, g * sqrtf(0.5f * (1 + pan)) * 1.4f, rate, delay + d / 343.0f);
    }
};
